# 电子琴（STM32 HAL）

基于 STM32F103C8 + HAL 库的八键电子琴。8 个按键对应 Do~Do' 八个音，蜂鸣器用 TIM3 PWM 驱动，OLED 实时显示当前音名，松手后有 1 秒渐弱余音。

## 硬件

| 功能 | 引脚 | 说明 |
| --- | --- | --- |
| 按键 Do ~ Do' | PA0 ~ PA7 | 内部上拉，按键另一端接 GND（按下为低） |
| 蜂鸣器 | PB0 | TIM3_CH3，AF_PP |
| OLED SCL / SDA | PB6 / PB7 | I2C1，SSD1306，7 位地址 0x3C |
| 板载 LED | PC13 | 开漏输出 |

**注意**：蜂鸣器必须与 MCU **共地**。面包板电源轨常在中间断开，跨接时要用跳线把两段 `+` 接 `+`、`-` 接 `-`，并用万用表通断档确认导通。

## 时钟与定时器

- 系统时钟 72MHz（外部 8MHz 晶振，PLL ×9）
- TIM3 挂 APB1，APB1 分频 2 → 定时器时钟 72MHz
- `Prescaler = 71` → 计数频率 **1MHz**（1 个计数 = 1μs）
- 因此 `ARR = 1000000 / f - 1` 直接得到目标频率的周期计数值

## 音高表

| 音名 | 频率 | ARR | 按键 |
| --- | --- | --- | --- |
| Do | 523 Hz | 1911 | PA0 |
| Re | 587 Hz | 1703 | PA1 |
| Mi | 659 Hz | 1517 | PA2 |
| Fa | 698 Hz | 1432 | PA3 |
| Sol | 784 Hz | 1275 | PA4 |
| La | 880 Hz | 1136 | PA5 |
| Si | 988 Hz | 1012 | PA6 |
| Do' | 1047 Hz | 955 | PA7 |

## 代码结构

```
Project/Core/
├── Inc/
│   ├── Buzzer.h      音名枚举 + loud_trim 响度补偿表
│   ├── Key.h         Tune 结构体 + 音名枚举
│   ├── OLED.h        SSD1306 驱动接口
│   └── main.h        BUZZER_LASTING（渐弱时长）
└── Src/
    ├── Buzzer.c      蜂鸣器：发声的完整链路
    ├── Key.c         按键扫描 + 消抖 + "最后按下优先"仲裁
    ├── OLED.c        I2C 软件驱动 SSD1306
    └── main.c        主循环
```

### Buzzer.c

| 函数 | 作用 |
| --- | --- |
| `Buzzer_On(tone)` | 入口：音名 → 频率 → 设置 PWM |
| `Buzzer_Transform(tone)` | 音名 → 频率查表（switch） |
| `Buzzer_Tone(freq, tone)` | 写 ARR（定音高）+ 写 CCR（定响度） |
| `Buzzer_Transform_Last(tone, time)` | 松手后按 `time` 衰减响度 |
| `Buzzer_Tone_Last(freq, time, tone)` | 同上，线性衰减到 0 |
| `Buzzer_Off()` | CCR 归零静音 |

响度由 `Buzzer.h` 里的 `loud_trim[]` 决定，是**按音高逐个手工校准**的占空比（百分数）：

```c
static const uint8_t loud_trim[9] = {
    0,                      /* 占位，tone 从 1 开始 */
    6, 15, 13, 4,           /* Do Re Mi Fa */
    11, 10, 9, 5,           /* Sol La Si Dol */
};
```

为什么需要它：蜂鸣器是**谐振器件，频响曲线不平**，523Hz 和 1047Hz 的机电转换效率差别很大；再加上人耳在 1kHz 附近最敏感，同样的声压级下低频听起来天然更弱。不补偿的话八个音响度会明显不齐。

### Key.c

`Key_Check()` 每 10ms 调用一次，返回当前应发声的音名（0 表示无按键）。三态状态机：

```
state 0  空闲      → 检测到任意键按下，进入 state 1 并记下时刻
state 1  消抖中    → 20ms 后仍在按，进入 state 2；否则回 state 0
state 2  等待松手  → 全部松开回 state 0；否则对 8 个键排序取最新
```

`Key_Press()` 的核心是 `tune_check` / `tune_time` 两个字段：

- **首次按下**（`tune_check == 0`）：记录 `tune_time = HAL_GetTick()`，置 `tune_check = 1`
- **持续按住**（`tune_check == 1`）：什么都不做，时间戳保持不变
- **松开**：两个字段都清 0

这样 `tune_time` 存的是**按下那一刻**的时间。state 2 里用冒泡排序按 `tune_time` 降序，取 `order[0]`，实现**多个键同时按住时，最后按下的那个响**。

> 关键点：时间戳只在按下的瞬间记一次。如果每次扫描都刷新成 `HAL_GetTick()`，同一轮里所有按住的键时间戳会完全相同，排序时"相等不交换"，结果永远选中索引最小的那个键，"最后按下优先"就失效了。

### main.c 主循环

```c
uint8_t key_state = Key_Check();
if (key_state) {
    Buzzer_On(key_state);            // 按住：满响度发声
    key_release = HAL_GetTick();
    key_last = key_state;
} else {
    uint32_t last_time = HAL_GetTick() - key_release;
    if (last_time < BUZZER_LASTING) {
        Buzzer_Transform_Last(key_last, last_time);   // 松手 1 秒内渐弱
    } else {
        key_last = 0;
        Buzzer_Off();                                    // 1 秒后静音
    }
}
OLED_ShowNum(3, 8, key_last, 1);
HAL_Delay(10);
```

## 可调参数

| 参数 | 位置 | 当前值 | 说明 |
| --- | --- | --- | --- |
| `BUZZER_LASTING` | `main.h` | 1000 | 松手后渐弱时长（ms） |
| `loud_trim[]` | `Buzzer.h` | 见上 | 各音响度补偿（占空比 %） |

`loud_trim` 需凭耳朵校准：逐个音对比，哪个偏弱就调大、偏响就调小。

## 编译与下载

Keil MDK 5 工程：

```
Project/MDK-ARM/Project.uvprojx
```

打开后 F7 编译，F8 下载。已验证 0 Error 0 Warning。

固件包：`Keil.STM32F1xx_DFP.2.4.0`、`ARM.CMSIS.5.0.1`。

CubeMX 配置文件：`Project/Project.ioc`（重新生成代码时注意，`.ioc` 里不会包含 `USER CODE` 段之外的手写代码）。

## 已知问题

1. **`BUZZER_LONDNESS` 已废弃**。`Buzzer.c` 第 3 行还留着这个宏，但 `Buzzer_Tone()` 已改用 `loud_trim[]`，宏不再被引用，可删除。
2. **`loud_trim[]` 定义在头文件**。`static const` 放在 `.h` 里，每个包含它的 `.c` 都会生成一份副本。目前只有 `Buzzer.c` 用到，影响不大，但更规范的做法是定义在 `.c`、`.h` 里只写 `extern` 声明。
3. **`BUZZER_LASTING` 定义在 `main.h`**。`Buzzer.c` 靠 `tim.h → main.h` 间接可见，能用但不干净，建议挪到 `Buzzer.h`。
4. **同时按下两个键时选不准确**。两个键若在同一次 `Key_Check()` 内按下，时间戳相同，排序相等不交换，会选中索引小的那个。10ms 轮询周期下，人手同时按的误差通常超过 10ms，实际很难察觉。
5. **TIM1_CH4（PA11）已配置但从未启动**。`tim.c` 里配了这路 PWM，`main.c` 只启动了 TIM3。若把蜂鸣器换到 PA11，需要补 `HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4)`。
6. **`loud_trim` 整数量化**。占空比只取整数百分比，低响度的音（如 Do=6、Fa=4）在渐弱时台阶较粗。

## 排查记录

开发过程中遇到的几个坑，留作参考：

- **蜂鸣器完全不响**：代码逻辑和编译都正确，最终定位到**面包板电源轨断开导致没有共地**，不是软件问题。
- **只有"哒哒哒"断续声**：按键状态机的 `break` 被漏掉，松手后仍然执行排序并返回非 0 值。
- **渐弱无效**：C 语言的整数除法。`time / 1000` 在 `time < 1000` 时恒为 0，必须先把操作数转成 `float` 再相除。只在第一项前面加 `(float)` 是不够的——后面每个除法仍会各自按整数算完。
- **多个键同时按永远响同一个音**：时间戳在按住期间被反复刷新，导致所有键时间戳相同。
