# OLED — 用 HAL 库驱动 I2C 屏幕

> STM32F103C8T6 + SSD1306（0.96 寸 128×64，4 针 I2C）+ STM32 HAL 库
>
> **本文档随学习进度同步更新：教到哪一步，就写到哪一步。**
> 「学习路线」是预告，「学习进度」里打勾的部分才是已经学完、可以直接抄的内容。

---

## 1. 工程信息

| 项目 | 内容 |
| --- | --- |
| MCU | STM32F103C8T6（LQFP48，64 KB Flash / 20 KB RAM） |
| 库 | STM32Cube HAL，固件包 FW_F1 V1.8.7 |
| 工程生成 | STM32CubeMX（`Project/Project.ioc`） |
| 编译工具 | Keil MDK-ARM（`Project/MDK-ARM/Project.uvprojx`） |
| 系统时钟 | HSI 8 MHz，未开 PLL |
| 外设 | 仅 I2C1 + SysTick |

### 目录结构

```
26.12.01 OLED/
├── README.md                    ← 本文档
└── Project/
    ├── Project.ioc              ← CubeMX 工程，改引脚/时钟从这里改
    ├── Core/
    │   ├── Inc/
    │   │   ├── main.h
    │   │   ├── i2c.h            ← MX_I2C1_Init 声明
    │   │   ├── OLED.h           ← 待你填写：对外接口
    │   │   └── OLED_Font.h      ← 现成字库（ASCII 8×16）
    │   └── Src/
    │       ├── main.c
    │       ├── i2c.c            ← I2C1 初始化 + 引脚复用
    │       └── OLED.c           ← 待你填写：驱动实现
    ├── Drivers/                 ← HAL 库与 CMSIS，不用动
    └── MDK-ARM/                 ← Keil 工程文件
```

---

## 2. 硬件连接

| OLED 引脚 | 接到 | 说明 |
| --- | --- | --- |
| VCC | 3.3 V | 不要接 5 V |
| GND | GND | 必须共地 |
| SCL | **PB6** | I2C1_SCL |
| SDA | **PB7** | I2C1_SDA |

模块自带的 4.7 kΩ 上拉电阻一般够用，不需要外接。如果屏幕时亮时不亮、或者程序卡在 I2C 传输里出不来，先把杜邦线换短、检查共地。

---

## 3. 当前 I2C 配置

`Project/Core/Src/i2c.c` 里 CubeMX 已经生成好，不用改：

```c
hi2c1.Instance             = I2C1;
hi2c1.Init.ClockSpeed      = 100000;                  // 100 kHz 标准模式
hi2c1.Init.DutyCycle       = I2C_DUTYCYCLE_2;
hi2c1.Init.AddressingMode  = I2C_ADDRESSINGMODE_7BIT; // 7 位地址
```

引脚在 `HAL_I2C_MspInit()` 里配成 `GPIO_MODE_AF_OD`（复用 + 开漏），这是 I2C 的硬性要求，原因第 1 步会讲。

> **地址备忘**：SSD1306 的 7 位地址是 `0x3C`，但 HAL 的接口要的是「左移一位后的 8 位地址」，所以代码里写 `0x78`。第 2 步会解释这个左移是怎么来的。

---

## 4. 学习路线

| 步骤 | 主题 | 学完能达到 |
| --- | --- | --- |
| 第 1 步 | I2C 协议本身 | 说清两根线怎么传一个字节、为什么必须开漏 + 上拉 |
| 第 2 步 | HAL 的 I2C 接口 | 会用 `HAL_I2C_IsDeviceReady` 确认屏幕在线 |
| 第 3 步 | OLED 的「命令 / 数据」 | 写出两个最底层函数，把 OLED.c 加进 Keil 工程 |
| 第 4 步 | 初始化序列 | 屏幕成功点亮（不再花屏/黑屏） |
| 第 5 步 | 显存模型：页与列 | 会算坐标，能整屏点亮、清屏 |
| 第 6 步 | 接上字库显示字符 | 屏幕显示 `Hello` |
| 第 7 步 | 封装成好用的接口 | `ShowString` / `ShowNum` / 清屏，main 里一行调用 |

---

## 5. 学习进度

### 第 0 步 · 准备工作 ✅（2026-12-01）

- [x] 确认芯片与工程：STM32F103C8T6 / Keil MDK / CubeMX
- [x] 确认 I2C1 已配置：PB6-SCL、PB7-SDA、100 kHz、7 位地址
- [x] 确认字库可用：`OLED_Font.h` 提供 `OLED_F8x16[95][16]`
- [x] 确认 `OLED.c` / `OLED.h` 为空文件，尚未加入 Keil 工程（第 3 步处理）

遗留事项：`OLED.c` 还没进 Keil 的编译列表，所以现在写代码也不会被编译——第 3 步一起解决。

补充：CubeMX 配置已逐项复核（第 6 节）。I2C 部分**一处都不用改**；唯一要改的是时钟，从 8 MHz 提到 72 MHz，原因是后续要学 ADC——详见第 6 节「时钟调整」。

### 第 1 步 · I2C 协议 ✅（2026-12-01）

#### 1.1 本质

两根线，所有设备并联在上面，靠**地址**区分跟谁说话。SCL 是主机打的时钟，SDA 是双向数据线。屏幕是从机，永远等主机发指令。

#### 1.2 为什么必须「开漏 + 上拉」

线上每个设备只有一个**能拉低、不能推高**的开关（开漏输出），线靠上拉电阻回高电平。

原因：若允许主动推高，A 设备推高、B 设备拉低时两个内部管子直接对顶，大电流烧芯片。开漏 + 上拉保证「谁都能拉低，没人能强推高」，出现**线与**——只要有一个拉低，整条线就是低。

对应代码：`i2c.c` 中 `GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;`

#### 1.3 三条时序规矩

1. SCL 高电平期间，SDA 必须稳定（这是采样时刻）
2. SCL 低电平期间，SDA 才允许变化（这是发送方改数据的窗口）
3. 起始 / 停止信号是规则 1 的**故意例外**

因为「SCL 高时 SDA 不该动」，所以一旦它在 SCL 高时动了，所有设备都能认出这是特殊事件：

| 条件 | 含义 |
| --- | --- |
| SCL 高，SDA **下降** | 起始信号 S — 总线被我占了 |
| SCL 高，SDA **上升** | 停止信号 P — 我说完了 |

#### 1.4 一个字节怎么传

- 8 位，**高位先发**（b7 → b0）
- 第 9 个时钟是 **ACK**：主机松开 SDA，从机若收到并认识这个地址，就把 SDA 拉低
- 第 9 个时钟 SDA 仍为高 = **NACK**，表示地址写错或线没通

#### 1.5 地址 0x3C 与 0x78

SSD1306 片内是 7 位地址 `0x3C`（二进制 `0111100`）。协议上发的是 8 位：7 位地址 + 1 位读写标志。

```
0x3C        = 0111100     7 位地址
0x3C << 1   = 01111000
0x3C << 1|0 = 0x78        最低位 0 = 写
```

**0x3C 和 0x78 是同一块屏**，前者不带读写位，后者带。HAL 接口要 8 位形式，代码里写 `0x78`。

#### 1.6 100 kHz 的代价（后面会用到）

| 量 | 值 |
| --- | --- |
| 1 bit | 10 µs |
| 1 字节（8 位 + 1 位 ACK） | 90 µs |
| 整屏显存 | 8 页 × 128 列 = 1024 字节 |
| 整屏刷新 | 1024 × 90 µs ≈ **92 ms** |

所以第 5 步清屏时屏幕会「刷」一下，是正常现象。SSD1306 实际支持 400 kHz，可压到约 23 ms，属于后期优化。

#### 1.7 自检（2026-12-01 已作答）

1. `AF_OD` 改成 `PP`（推挽）会坏在哪？
   **答**：推挽下若主机推高、从机同时拉低，电流从 VDD 经主机上管 → 总线 → 从机下管 → GND，中间几乎无阻抗，可达几十 mA，远超 GPIO 的 25 mA 上限，烧 GPIO 或烧从机。开漏 + 上拉是硬性要求。
2. 第 9 个时钟 SDA 为高（NACK），最可能的原因？
   **答**：见下方排查表，最高频是地址写错。
3. 100 kHz 下 1 个字节耗时？
   **答**：90 µs（8 位 + 1 位 ACK = 9 个时钟 × 10 µs）。

#### 1.8 NACK / 通信失败排查表

ACK 出现的位置不同，含义完全不同：

| NACK 位置 | 含义 |
| --- | --- |
| **地址帧**第 9 个时钟 | 总线无设备认此地址 → 地址错、从机未上电、未共地 |
| **数据帧**第 9 个时钟 | 从机收到但拒收 → 从机忙/缓冲满（SSD1306 基本不会） |

按出现频率排的故障表：

| 现象 | 最可能原因 | 验证方法 |
| --- | --- | --- |
| 每次都 NACK | **地址错**：`0x3C` 忘了左移成 `0x78`；或模块 ADDR 脚接高，实际为 `0x3D` → `0x7A` | 两个地址都试，必有一个通 |
| 偶发 NACK | 接触不良、上拉不足、线太长（分布电容大） | 换短杜邦线；把 100 kHz 降到 50 kHz 试 |
| 卡在 `BUSY` 超时（非 NACK） | **SCL 断** | 示波器看 SCL 有无波形 |
| 表现成 NACK | **SDA 断**（主机读到浮空高电平） | 万用表量 SDA 空闲电压，应为 3.3 V |
| 首次成功，之后全超时 | **总线被拉死**：上次传输被复位打断，从机仍攥着 SDA | 断电重上电恢复即可确认 |

> **F1 经典坑**：程序中途复位或 Keil 点了 Stop，从机可能还停在「正在输出低电平」的状态，主机再发 START 就永久 BUSY。**断电重上电即恢复** —— 若断电就好，不是代码写错。

### 第 2 步 · HAL 的 I2C 接口 ✅（2026-12-01）

#### 2.1 函数家族

| 函数 | 作用 | OLED 是否用 |
| --- | --- | --- |
| `HAL_I2C_Master_Transmit` | 主机发一串字节 | ✅ 写屏用 |
| `HAL_I2C_Master_Receive` | 主机收一串字节 | ❌ SSD1306 只写不读 |
| `HAL_I2C_IsDeviceReady` | 只发地址，探测应答 | ✅ 本步主角 |
| `HAL_I2C_Mem_Write` / `Mem_Read` | 带「寄存器地址」的读写 | ❌ 见下方警告 |
| `..._IT` / `..._DMA` | 中断 / DMA 版 | 暂不用 |

> **坑**：很多教程用 `HAL_I2C_Mem_Write` 驱动 SSD1306，因为「写命令」看起来像「写寄存器」。但 `Mem_Write` 会**额外多发一个存储器地址字节**，SSD1306 不认这套，结果是花屏或毫无反应。SSD1306 只能用 `Master_Transmit`。

#### 2.2 为什么先用 `IsDeviceReady`

它内部就是第 1 步时序图的**最短版本**：

```
START → 发地址 0x78 → 等第 9 个时钟 → 收到 ACK？ → STOP
```

**不发任何数据**，因此不会破坏屏幕状态、不触发初始化，纯粹是「0x78 在不在」。一次约 90 µs，可放心在开机时调用。

#### 2.3 四个参数

```c
HAL_I2C_IsDeviceReady(&hi2c1, OLED_I2C_ADDR, 3, 100);
//                  句柄    8位地址      重试 超时(ms)
```

- **地址必须左移过**：传 `0x78` 而非 `0x3C`。建议写成 `#define OLED_I2C_ADDR (0x3C << 1)`，一眼看出 `0x3C` 的来源。
- **重试 3 次**：偶发干扰能救回；超过 3 次失败说明是硬件问题。
- **超时单位 ms**：绝不用 `HAL_MAX_DELAY`，否则总线被拉死时程序永久卡住，难以与「单片机挂了」区分。100 ms 足够。

#### 2.4 返回值对照

| 返回值 | 数值 | 含义 | 查什么 |
| --- | --- | --- | --- |
| `HAL_OK` | 0x00 | 有人应答 | 硬件通了 |
| `HAL_ERROR` | 0x01 | 收到 NACK | 地址错（最常见）或从机未上电 |
| `HAL_BUSY` | 0x02 | 总线忙 | 上次传输未结束 / 总线被拉死 |
| `HAL_TIMEOUT` | 0x03 | 超时 | SCL/SDA 断路、未共地、上拉缺失 |

`hi2c1.ErrorCode` 细分：

| 值 | 宏 | 含义 |
| --- | --- | --- |
| 0x00 | — | 无错误 |
| 0x04 | `HAL_I2C_ERROR_AF` | Acknowledge Failure，即 NACK |
| 0x20 | `HAL_I2C_ERROR_TIMEOUT` | 超时 |
| 0x01 | `HAL_I2C_ERROR_BERR` | 总线错误（START/STOP 位置异常） |

#### 2.5 验证代码（只改 main.c，不动 OLED.c）

三个 USER CODE 区分别插入：

```c
/* USER CODE BEGIN PD */
#define OLED_I2C_ADDR   (0x3C << 1)     /* 7 位地址左移一位，得 0x78 */
/* USER CODE END PD */

/* USER CODE BEGIN PV */
volatile HAL_StatusTypeDef probe_ret;
volatile uint32_t probe_err;
/* USER CODE END PV */

/* USER CODE BEGIN 2 */   /* 位置：MX_I2C1_Init(); 之后 */
probe_ret = HAL_I2C_IsDeviceReady(&hi2c1, OLED_I2C_ADDR, 3, 100);
probe_err = hi2c1.ErrorCode;
/* USER CODE END 2 */
```

`volatile` 不能省，否则编译器可能把变量优化掉，调试器里看不到。

#### 2.6 在 Keil 里看结果

1. 在 `probe_err = hi2c1.ErrorCode;` 行左侧灰边点击设断点
2. `Ctrl+F5` 进入调试（需先 Rebuild）
3. `F5` 全速运行，停在断点
4. `View → Watch Windows → Watch 1`，输入 `probe_ret` 与 `probe_err`

正常结果：`probe_ret = 0x00`。

#### 2.7 失败排查顺序

1. **先试 `0x7A`**：把宏改成 `(0x3D << 1)`，部分模块 ADDR 脚接高，地址为 `0x3D`。
2. **量电压**：万用表量 SCL / SDA 对 GND，空闲应为 **3.3 V**；不到说明上拉失效。
3. **查共地**：万用表蜂鸣档确认 OLED 的 GND 与 STM32 的 GND 相连。
4. **缩短杜邦线**：超过 20 cm 开始不可靠。
5. **断电重上电**：从机可能仍攥着 SDA 不放。

### 第 3 步 · 命令与数据 ✅（2026-12-01）

#### 3.1 控制字节：SSD1306 的方言

SSD1306 只有一个 I2C 地址，没有额外引脚区分命令和数据。办法是：**每个传输段的第一个字节是「控制字节」**。

| 控制字节 | 二进制 | Co | D/C# | 含义 |
| --- | --- | --- | --- | --- |
| `0x00` | `0000 0000` | 0 | 0 | 后续全为**命令** |
| `0x40` | `0100 0000` | 0 | 1 | 后续全为**数据** |

`D/C#` = Data/Command（`#` 表示低有效）；`Co` = Continuation，0 表示后续同类字节连续发送、不再插控制字节。

写一条命令（`0xAE` 关显示）时线上实际是：

```
[START] [0x78] [ACK] [0x00] [ACK] [0xAE] [ACK] [STOP]
         地址          控制字节   命令
```

**一次写命令 = 发 2 个字节，不是 1 个。** 新手最常见的错误就是只发 1 字节：地址正确、ACK 正常、不报任何错，但屏幕永远没反应。

> 控制字节必须与内容在**同一个传输段**内。拆成两次传输会插入 `STOP`+`START`，第二段没有控制字节，行为未定义。

#### 3.2 `Core/Inc/OLED.h`

```c
#ifndef __OLED_H
#define __OLED_H

#include <stdint.h>

#define OLED_I2C_ADDR   (0x3C << 1)     /* 7 位地址左移一位 = 0x78 */

void OLED_WriteCommand(uint8_t cmd);
void OLED_WriteData(uint8_t dat);

#endif /* __OLED_H */
```

用 `<stdint.h>` 而非 `main.h`，使 `OLED.h` 不依赖 CubeMX 生成的文件；第 6 步包含字库时正需要它先提供 `uint8_t`。

#### 3.3 `Core/Src/OLED.c`

```c
#include "OLED.h"
#include "i2c.h"        /* 提供 hi2c1 与 HAL_I2C_Master_Transmit */

void OLED_WriteCommand(uint8_t cmd)
{
    uint8_t buf[2];

    buf[0] = 0x00;      /* 控制字节: Co=0, D/C#=0 -> 后续为命令 */
    buf[1] = cmd;

    HAL_I2C_Master_Transmit(&hi2c1, OLED_I2C_ADDR, buf, 2, 100);
}

void OLED_WriteData(uint8_t dat)
{
    uint8_t buf[2];

    buf[0] = 0x40;      /* 控制字节: Co=0, D/C#=1 -> 后续为数据 */
    buf[1] = dat;

    HAL_I2C_Master_Transmit(&hi2c1, OLED_I2C_ADDR, buf, 2, 100);
}
```

此处刻意不检查返回值：SSD1306 只要地址正确必然 ACK，命令失败也无补救手段。错误处理统一留到第 7 步。

#### 3.4 把 OLED.c 加入 Keil 工程

1. 打开 `Project/MDK-ARM/Project.uvprojx`
2. 左侧 `Project` 窗口找到分组 **`Application/User/Core`**（与 `main.c`、`i2c.c` 同组）
3. 右键该分组 → **`Add Existing Files to Group 'Application/User/Core'...`**
4. 定位到 `..\Core\Src`；列表为空时把文件类型改为 **`All files (*.*)`**
5. 选中 `OLED.c` → `Add` → `Close`
6. 展开分组确认 `OLED.c` 已出现

头文件路径无需修改，`../Core/Inc` 已在 `IncludePath` 中。

#### 3.5 验证

屏幕**不会有任何变化**，因为尚未发送初始化序列，SSD1306 上电后处于关闭状态。

1. 编译（`F7`）应为 `0 Error(s), 0 Warning(s)`。若报 `undefined symbol OLED_WriteCommand`，说明 3.4 添加失败。
2. `main.c` 的 `/* USER CODE BEGIN Includes */` 加 `#include "OLED.h"`，`/* USER CODE BEGIN 2 */` 中调用 `OLED_WriteCommand(0xAE);`
3. 在 `HAL_I2C_Master_Transmit` 行设断点，调试运行，看返回值是否为 `HAL_OK`

> `HAL_OK` 只证明「2 个字节被收下」，不证明「命令被正确执行」——SSD1306 对任何字节都 ACK。真正的验收在第 4 步：初始化完成后屏幕必须亮。

#### 3.6 一处必须清理

第 2 步曾在 `main.c` 的 `/* USER CODE BEGIN PD */` 中定义 `#define OLED_I2C_ADDR (0x3C << 1)`，与 `OLED.h` 重复。**删掉 main.c 里的那份**，统一使用 `OLED.h`。

两份完全相同的定义编译器不报错，但以后改地址只改一处会出现「改了不生效」的疑难问题。**一个东西只在一处定义。**

#### 3.7 宏定义的边界：不要包电平

**结论：不要定义 `SCL_H()` / `SDA_L()` 这类电平宏。** 那是**软件 I2C** 的写法。

| | 硬件 I2C（本项目） | 软件 I2C |
| --- | --- | --- |
| 驱动者 | I2C1 外设硬件 | CPU 用 `HAL_GPIO_WritePin` 逐位写 |
| 引脚模式 | `GPIO_MODE_AF_OD` 复用开漏 | `GPIO_MODE_OUTPUT_OD` 普通输出 |
| 谁控制 SCL 翻转 | 外设按 CCR 自动翻转 | 代码调 `SCL_H()` / `SCL_L()` |
| 起始/停止 | 外设自动生成 | 代码手动摆时序 |
| 需要电平宏 | **不需要** | 必须有 |

PB6/PB7 已交给 I2C1 外设，AF 模式下引脚输出由外设接管，`HAL_GPIO_WritePin` 写的 `ODR` 被硬件忽略，**写了不生效**，只会造成「我明明控制了却没反应」的错觉。

> **`ReadPin` 在 AF 模式下仍然有效**（`IDR` 始终反映真实电平）。这是唯一该碰引脚的地方，可用于检测总线是否被拉死。**只读不写。**

#### 3.8 该定义的三个宏

包「易变配置」，不包「物理电平」：

```c
/* ---- 私有配置，放 OLED.c 中，不进头文件 ---- */
#define OLED_I2C        (&hi2c1)    /* 换 I2C 外设只改这一行 */
#define OLED_TIMEOUT    100         /* 单次传输超时(ms) */

#define OLED_CTRL_CMD   0x00        /* Co=0, D/C#=0 -> 后续为命令 */
#define OLED_CTRL_DATA  0x40        /* Co=0, D/C#=1 -> 后续为数据 */
```

| 宏 | 解决什么问题 |
| --- | --- |
| `OLED_I2C` | 换到 I2C2 或挂第二块屏时，只改一行，不必满文件搜 `&hi2c1` |
| `OLED_TIMEOUT` | 超时是最常调参数（线长/干扰大要加大），不该散落在调用里 |
| `OLED_CTRL_CMD` / `_DATA` | 消灭魔数 `0x00`/`0x40`；若手滑写成 `0x04`，屏幕会**静默出错**，具名宏能在 review 时看出 |

**分工原则：这四个宏放 `OLED.c`，不放 `OLED.h`。** 外部不需要知道用哪个句柄、超时多少。头文件只暴露「能干什么」，`.c` 隐藏「怎么干」。

封装的实质：**对外最小接口，对内最大自由。** 以后改用中断/DMA 传输，只动 `OLED.c`，`main.c` 一行不改。

#### 3.9 何时才真需要 SCL/SDA 宏

1. **改用软件 I2C**（引脚不够、或 I2C 外设损坏）—— 那时 SCL/SDA 就是普通 GPIO，宏是刚需。
2. **做 I2C 总线恢复** —— F1 经典故障：从机把 SDA 拉死，硬件 I2C 再也发不出 START。标准做法是临时把 SCL 切成普通 GPIO，手动打 9 个时钟逼从机释放 SDA，再切回复用模式。此时需要 `SCL_H()` / `SCL_L()`。

第 2 种是排障工具而非日常驱动，等真正遇到 BUSY 卡死时再加。

#### 3.10 代码复核（2026-12-01）

复核发现并修正 3 处：

| 问题 | 位置 | 修正 |
| --- | --- | --- |
| 缺 `#include "OLED.h"`，`OLED_I2C_ADDR` 未定义 → 编译报 `#20: identifier undefined` | `main.c` USER CODE Includes | 补上 include |
| 魔数 `0x00` 未走宏 | `OLED.c` `OLED_WriteCommand` | 改为 `OLED_CTRL_CMD` |
| 宏缺括号，`&hi2c1` 存在运算符优先级隐患 | `OLED.c` | 改为 `(&hi2c1)` |

最终 `OLED.c` 头部：

```c
#include "OLED.h"
#include "i2c.h"
#include "OLED_Font.h"      /* 第 6 步启用；位置必须在 OLED.h 之后 */

#define OLED_I2C        (&hi2c1)
#define OLED_TIMEOUT    100

#define OLED_CTRL_CMD   0x00
#define OLED_CTRL_DATA  0x40
```

字库提前包含时会报 `#177-D: variable "OLED_F8x16" was declared but never referenced`，第 6 步用上即消失，可忽略。

> **宏带运算符必须整体加括号。** 否则 `OLED_I2C->Instance` 会展开成 `&hi2c1->Instance`，因 `->` 优先级高于 `&`，实际等于 `&(hi2c1->Instance)`，语义全变，且可能编译通过后跑飞。

### 第 4 步 · 初始化序列 ✅（2026-12-02）

#### 4.1 为什么上电后不亮

SSD1306 出厂处于关闭状态，内部寄存器为「通用默认值」，不保证适配 128×64。点亮不是一条命令，而是**按序配置 20 多条命令**。顺序有讲究：电荷泵必须在开显示之前打开，否则开了也是黑的。

#### 4.2 三条必须懂的命令

**① `0x8D, 0x14` —— 电荷泵（最关键）**

OLED 发光需 7~9 V，模块只供 3.3 V，靠 SSD1306 内部电荷泵升压。`0x8D` 后跟的参数 `0x14`（`1010b`）bit2=1 为开启，`0x10` 为关闭。

**「初始化全对但屏幕全黑」的头号原因**就是漏了这条或误写成 `0x10`——不报任何错。

**② `0x20, 0x00` —— 内存寻址模式**

| 参数 | 模式 | 行为 |
| --- | --- | --- |
| `0x00` | 水平 | 列自动 +1，到 127 后跳下一页第 0 列 |
| `0x01` | 垂直 | 行自动 +1，到 7 后跳下一列第 0 页 |
| `0x02` | 页 | **不自动递增**，每页需手动设光标 |

选 `0x00`，可直接连续写入 1024 字节。选 `0x02` 则每页都要重设位置。此选择决定第 5 步的写法。

**③ `0xA8, 0x3F` —— 多路复用率**

64 行 → 参数 = 64 − 1 = `0x3F`。设错症状：图像纵向压缩、上下重复、或只有半屏有内容。

#### 4.3 代码

`OLED.h` 增加声明：

```c
void OLED_Init(void);
```

`OLED.c` 增加实现：

```c
void OLED_Init(void)
{
    HAL_Delay(100);                 /* 上电等待 VDD 稳定，必须保留 */

    /* ---- 第一组：基础配置 ---- */
    OLED_WriteCommand(0xAE);        /* 关显示 */
    OLED_WriteCommand(0xD5);        /* 时钟分频 / 振荡频率 */
    OLED_WriteCommand(0x80);
    OLED_WriteCommand(0xA8);        /* 多路复用率 */
    OLED_WriteCommand(0x3F);        /* 64 行 (0x3F + 1) */
    OLED_WriteCommand(0xD3);        /* 显示偏移 */
    OLED_WriteCommand(0x00);
    OLED_WriteCommand(0x40);        /* 显示起始行 = 0 */

    /* ---- 第二组：方向与硬件参数 ---- */
    OLED_WriteCommand(0xA1);        /* 段重映射：左右正常 (0xA0 为反) */
    OLED_WriteCommand(0xC8);        /* COM 扫描：上下正常 (0xC0 为反) */
    OLED_WriteCommand(0xDA);        /* COM 引脚硬件配置 */
    OLED_WriteCommand(0x12);        /* 交替 COM，适配 128x64 */
    OLED_WriteCommand(0x81);        /* 对比度 */
    OLED_WriteCommand(0xCF);
    OLED_WriteCommand(0xD9);        /* 预充电周期 */
    OLED_WriteCommand(0xF1);
    OLED_WriteCommand(0xDB);        /* VCOMH 电压 */
    OLED_WriteCommand(0x30);

    /* ---- 第三组：寻址、电源与显示开关 ---- */
    OLED_WriteCommand(0x20);        /* 内存寻址模式 */
    OLED_WriteCommand(0x00);        /* 水平寻址 */
    OLED_WriteCommand(0x8D);        /* 电荷泵 */
    OLED_WriteCommand(0x14);        /* 开启（0x10 为关闭） */
    OLED_WriteCommand(0xA4);        /* 显示跟随 RAM（0xA5 为强制全亮） */
    OLED_WriteCommand(0xA6);        /* 正常显示（0xA7 为反色） */
    OLED_WriteCommand(0xAF);        /* 开显示 */
}
```

`HAL_Delay(100)` 不可删：SSD1306 上电内部复位需时间，过早发命令不被接受。用 `HAL_Delay` 而非空循环，主频变更后仍有效。

#### 4.4 其余命令速查（不必背）

| 命令 | 作用 | 改动后果 |
| --- | --- | --- |
| `0xD5, 0x80` | 振荡频率与分频 | 影响刷新率与闪烁 |
| `0xD3, 0x00` | 显示整体偏移 | 非 0 会让画面上下滚一段 |
| `0x40` | 显示起始行 | 用于滚屏动画，通常填 0 |
| `0x81, 0xCF` | 对比度 0x00~0xFF | 调亮度，嫌暗可加大 |
| `0xD9, 0xF1` | 预充电周期 | 影响亮度与功耗 |
| `0xDB, 0x30` | VCOMH 电压 | 影响对比度，不建议乱改 |
| `0xA4` | 显示跟随 RAM | 换 `0xA5` 强制全亮（调试用） |
| `0xA6` | 正常显示 | 换 `0xA7` 全屏反色 |

#### 4.5 验证技巧：用 `0xA5` 区分「点亮了但全黑」和「没点亮」

初始化完成后屏幕是「已开启但全黑」，与未上电状态肉眼几乎无差别，极易误判失败。

把 `0xA4` 临时改为 `0xA5`（Entire Display ON，忽略显存、强制所有像素点亮）：

- **整屏变白** → 初始化全部正确，改回 `0xA4` 继续
- **仍全黑** → 查电荷泵与 `0xAF`

> 以后调 OLED 遇到「不亮」，第一个动作就是发 `0xA5`。

#### 4.6 调用位置

`main.c` 的 `/* USER CODE BEGIN 2 */` 中调用 `OLED_Init();`。

必须在 `MX_I2C1_Init();` 之后（`hi2c1` 尚未初始化时调用等于操作空句柄），且**只调用一次**，不可放入 `while(1)`，否则周期性重新初始化导致闪屏。

#### 4.7 失败对照表

| 症状 | 原因 |
| --- | --- |
| 全黑，`0xA5` 也不亮 | 电荷泵未开（参数非 `0x14`）、`0xAF` 未发、或 `HAL_Delay(100)` 被删 |
| 全黑但 `0xA5` 能全白 | 初始化正确，仅显存无数据 —— 正常，第 5 步才写内容 |
| 图像上下颠倒 | `0xC8` 写成 `0xC0` |
| 图像左右镜像 | `0xA1` 写成 `0xA0` |
| 只有上半屏有内容 / 图像压扁 | `0xA8` 参数非 `0x3F` |
| 横向条纹或隔行缺失 | `0xDA` 参数非 `0x12` |

### 第 5 步 · 显存模型 ⬜

_（待补充）_

### 第 6 步 · 字库与显示 ⬜

_（待补充）_

### 第 7 步 · 接口封装 ⬜

_（待补充）_

---

## 6. CubeMX 配置核对（2026-12-01 复核，无需改动）

| 配置项 | 当前值 | 结论 |
| --- | --- | --- |
| 芯片 | STM32F103C8T6 / LQFP48 | ✅ |
| 时钟源 | HSI 8 MHz，未开 PLL | ✅ 够用 |
| SYSCLK / APB1 | 8 MHz / 8 MHz | ✅ I2C 时序除得尽 |
| I2C1 | 100 kHz，标准模式，7 位地址 | ✅ |
| 引脚 | PB6=SCL、PB7=SDA，`GPIO_MODE_AF_OD` | ✅ |
| 调试口 | PA13/PA14 SWD | ✅ 不能动 |
| 中断 | 仅 SysTick（优先级 15） | ✅ 阻塞式传输不需要 I2C 中断 |
| 堆栈 | Heap 0x200 / Stack 0x400 | ✅ |
| 优化等级 | `CompilerOptimize=6` | ✅ |
| 全断言 | `HalAssertFull=false` | ✅ 不影响 |

**8 MHz 主频为什么不影响 I2C**：SCL 由 PCLK1 分频得到，8 MHz ÷ (2 × 40) = 100 kHz，整除，时序准确。主频低只影响 CPU 运算，不影响 I2C 波形。刷屏的瓶颈是 I2C 的 92 ms，不是 CPU。

### 现阶段「不要改」的三项

1. **100 kHz → 400 kHz**：400 kHz 对杜邦线分布电容 + 模块 4.7 kΩ 上拉已接近临界，上升沿变缓会导致偶发 NACK。等第 7 步跑通且有波形可看时再提速。
2. **开 I2C 中断 / DMA**：阻塞式 `HAL_I2C_Master_Transmit` 会直接返回错误码，出错一眼能看出是超时还是 NACK；中断方式把错误藏进回调，不利于定位。
3. **换引脚**：`i2c.c` 已按 PB6/PB7 初始化，换脚需重新接线并重新生成，平白增加变量。

### 时钟调整：确定要改（为后续 ADC 铺路）

**决定：把 8 MHz HSI 改成 72 MHz（HSE + PLL ×9）。** 对 OLED 本身没收益（瓶颈在 I2C 的 92 ms），但后续要学 ADC，主频直接决定 ADC 时钟上限。

F103 的 ADC 时钟上限 **14 MHz**，来源是 PCLK2 经 ÷2/÷4/÷6/÷8 分频：

| 主频 | PCLK2 | ADC 预分频 | ADC 时钟 | 一次 12 位转换（14 周期） | 理论采样率 |
| --- | --- | --- | --- | --- | --- |
| 8 MHz | 8 MHz | ÷2 | 4 MHz | 3.5 µs | ≈ 286 kSPS |
| 72 MHz | 72 MHz | ÷6 | 12 MHz | 1.17 µs | ≈ 857 kSPS |

差 3 倍。8 MHz 下想验证「采样率」「转换时间」这类概念会处处撞墙。

改主频的成本随代码量增长：现在 `OLED.c` 是空的，零返工；等第 4 步写完带延时的初始化序列再改就要逐个核对。

#### 操作步骤（CubeMX 6.11.1）

前提：板上有标 `8.000` 的 8 MHz 晶振。

1. 打开 `Project/Project.ioc`
2. `System Core` → `RCC` → `High Speed Clock (HSE)` 选 `Crystal/Ceramic Resonator`
3. 切到 `Clock Configuration` 标签
4. `PLL Source Mux` 选 **HSE**；`PLLMul` 选 **×9**；`System Clock Mux` 选 **PLLCLK**
5. `HCLK (MHz)` 输入框填 **72** 后回车，让 CubeMX 自动算分频
6. 核对：`AHB /1`、**`APB1 /2`**（APB1 上限 36 MHz，必须分频）、`APB2 /1`
7. 无红色/橙色警告后 `GENERATE CODE`

#### 生成后验证

`Core/Src/main.c` 的 `SystemClock_Config()` 应出现三个标志：

```c
RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
RCC_OscInitStruct.HSEState       = RCC_HSE_ON;
RCC_OscInitStruct.PLL.PLLState   = RCC_PLL_ON;
RCC_OscInitStruct.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
RCC_OscInitStruct.PLL.PLLMUL     = RCC_PLL_MUL9;
RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
```

`RCC_PLL_MUL9` + `RCC_HCLK_DIV2` + `FLASH_LATENCY_2` 三个都对，就是 72 MHz。Keil 里按 **Rebuild**（不是 Build），因为 `system_stm32f1xx.c` 也变了。

#### 没有晶振时的备选

`PLL Source` 选 `HSI/2`，`PLLMul` 选 **×16** → 64 MHz。ADC 侧 `64 ÷ 6 = 10.67 MHz < 14 MHz`，可用。代价是 HSI 精度 ±1%，学 ADC 阶段无影响。

> **已生成后的复核结果（2026-12-01）**：`main.c` 中确认 `RCC_HSE_ON` + `RCC_PLLSOURCE_HSE` + `RCC_PLL_MUL9` + `RCC_HCLK_DIV2` + `FLASH_LATENCY_2`，`HSE_VALUE = 8000000U`，全部正确。
>
> **遗留提醒**：时钟树右下角 `ADC Prescaler = /2 → 36 MHz` 超过 F103 的 14 MHz 上限。当前 ADC 未启用，该值是灰色占位。将来启用 ADC 时 CubeMX 应自动改为 `/6 = 12 MHz`，务必核对。同理 `To USB = 72 MHz` 也不合法（需 48 MHz），因 USB 未启用而无害。

#### 两条从现在开始的规矩

1. **延时一律用 `HAL_Delay()`**，绝不写 `for(i=0;i<10000;i++);` 空循环 —— 空循环时间绑定主频，主频一改全废。
2. **ADC 引脚现在不配**，学 ADC 时再加，避免工程里多出无关代码干扰 I2C 排查。

### 其他可选改动（非必需）

**加 LED 输出脚**（很多最小系统板 PC13 有板载 LED，低电平点亮）：用于区分「程序卡死」与「程序在跑但屏无反应」。有 SWD 调试器时非必需。

### ⚠ 必须记住的坑

**CubeMX 点 GENERATE CODE 会重写 `Project.uvprojx`。**

`OLED.c` 目前不在 Keil 编译列表里，第 3 步才会加进去。之后如果又去 CubeMX 重新生成，Keil 工程索引被整体覆盖，**`OLED.c` 会从编译列表消失**。症状很迷惑：代码写了、编译不报错，但函数就是「未定义」或改动完全不生效。

规矩：**要么现在把 CubeMX 一次改完，要么以后每次生成完都去 Keil 里核对文件列表。** `OLED.c` / `OLED.h` 文件本身不会被删（不归 CubeMX 管），被覆盖的只是 Keil 的工程索引。

---

## 7. 注意事项

**字库是「定义」不是「声明」。** `OLED_Font.h` 里写的是 `const uint8_t OLED_F8x16[][16] = {...}`，这是变量定义。头文件只能被**一个** `.c` 包含（也就是 `OLED.c`），否则链接时会报重复定义。其他文件要显示文字，只包含 `OLED.h` 就够了。

**头文件的包含顺序有坑。** `OLED_Font.h` 里用了 `uint8_t` 却没有 `#include <stdint.h>`，所以 `OLED.c` 里必须保证先包含带标准类型的头文件（`main.h` 或 `stdint.h`），再包含 `OLED_Font.h`。

**CubeMX 重新生成代码会覆盖 `main.c`。** 自己写的代码只放在 `/* USER CODE BEGIN */` 和 `/* USER CODE END */` 之间。`OLED.c` / `OLED.h` 不是 CubeMX 管的文件，随便写。
