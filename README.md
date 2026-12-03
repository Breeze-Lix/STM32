# OLED — 用 HAL 库驱动 I2C 屏幕

> STM32F103C8T6 + SSD1306（0.96 寸 128×64，4 针 I2C）+ STM32 HAL 库
>
> **本文档随学习进度同步更新：教到哪一步，就写到哪一步。**
> 「学习路线」是预告，「学习进度」里打勾的部分才是已经学完、可以直接抄的内容。

## 进度总览

| 步骤 | 主题 | 状态 | 主要产出 |
| --- | --- | --- | --- |
| 0 | 工程勘察 / 配置核对 | ✅ | 时钟改至 72 MHz |
| 1 | I2C 协议 | ✅ | 开漏、时序、地址、时间账 |
| 2 | HAL 的 I2C 接口 | ✅ | `IsDeviceReady` 验证 `0x78` 在线 |
| 3 | 命令与数据 | ✅ | `OLED_WriteCommand` / `OLED_WriteData` |
| 4 | 初始化序列 | ✅ | `OLED_Init`（批量发送 23 条） |
| 5 | 显存模型：页与列 | ✅ | `OLED_SetCursor` / `OLED_Clear` / `OLED_Test` |
| 6 | 字库与显示字符 | ✅ | `OLED_ShowChar` / `OLED_ShowString` |
| 7 | 接口封装：显示数字 | ✅ | `ShowNum` / `ShowSignedNum` / `ShowHexNum` / `ShowBinNum` |

**模块状态：已完成。** 12 个函数、4 行数字显示实测通过。

**已实测确认**：`0x78` 有应答（`probe_ret = 0x00`、`probe_err = 0x00`）；`OLED_Test(0x0F)` 出现 **8 条亮纹**且首条位于屏幕顶端（bit0 在页内最上）；屏幕为 **128×64**。

---


## 1. 工程信息

| 项目 | 内容 |
| --- | --- |
| MCU | STM32F103C8T6（LQFP48，64 KB Flash / 20 KB RAM） |
| 库 | STM32Cube HAL，固件包 FW_F1 V1.8.7 |
| 工程生成 | STM32CubeMX（`Project/Project.ioc`） |
| 编译工具 | Keil MDK-ARM（`Project/MDK-ARM/Project.uvprojx`） |
| 系统时钟 | **HSE 8 MHz + PLL ×9 = 72 MHz**（APB1 36 MHz / APB2 72 MHz） |
| 外设 | I2C1 + SysTick |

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
    │   │   ├── OLED.h           ← 对外接口（地址宏 + 函数原型）
    │   │   └── OLED_Font.h      ← 现成字库（ASCII 8×16）
    │   └── Src/
    │       ├── main.c
    │       ├── i2c.c            ← I2C1 初始化 + 引脚复用
    │       └── OLED.c           ← 驱动实现（底层 / 初始化 / 光标 / 字符）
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

遗留事项（已解决）：~~`OLED.c` 未加入 Keil 编译列表~~ → 第 3 步已完成，`uvprojx` 中已含 `OLED.c`。

CubeMX 复核结论见第 6 节：I2C 部分一处未改；时钟已由 8 MHz HSI 改为 **72 MHz（HSE + PLL ×9）**，生成后核对通过。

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

**② 寻址模式 —— 必须与 `OLED_SetCursor` 配套（2026-12-02 修正）**

`0x20` 设置内存寻址模式：

| 参数 | 模式 | 行为 |
| --- | --- | --- |
| `0x00` | 水平 | 列自动 +1，到 127 后跳下一页第 0 列 |
| `0x01` | 垂直 | 行自动 +1，到 7 后跳下一列第 0 页 |
| `0x02` | 页（**复位默认**） | **不自动递增**，每页需手动设光标 |

**本项目采用页寻址（不发送 `0x20` 命令）。**

原因：`0xB0 | Y` 命令在手册中的全名是「Set Page Start Address for **Page Addressing Mode**」，**只对页寻址有效**。若发送了 `0x20, 0x00`（水平寻址），再调用 `OLED_SetCursor()`，`0xB0` 会被硬件静默忽略，页地址不变——所有文字叠在同一页，且不报任何错。

两种方案互斥，不可混用：

| | 方案 A（本项目，同江科大） | 方案 B |
| --- | --- | --- |
| 寻址模式 | 页寻址（默认，不设 `0x20`） | 水平寻址（`0x20, 0x00`） |
| 定位 | `0xB0\|Y` 设页 + `0x10`/`0x00` 设列 | `0x21` 设列范围 + `0x22` 设页范围 |
| 整屏 1024 字节 | 每页需重设光标（8 次） | 一次连续写完 |
| 逐字定位 | Y 即页号，直观 | 需换算地址 |
| 适用 | 显示文字、按行刷新 | 整屏绘图、全屏刷新 |

选方案 A 的理由：与江科大源码一致，第 5 步的 `SetCursor` / `Clear` / `ShowChar` 可原样沿用；页寻址是复位默认值，代码更短；「Y = 页号、X = 列号」比地址偏移好理解。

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

    /* ---- 第三组：电源与显示开关 ---- */
    /* 不发送 0x20：SSD1306 复位后即为页寻址模式(0x02)，
       与第 5 步 OLED_SetCursor 中的 0xB0 命令配套。详见 4.2 ② */
    OLED_WriteCommand(0x8D);        /* 电荷泵 */
    OLED_WriteCommand(0x14);        /* 开启（0x10 为关闭） */
    OLED_WriteCommand(0xA4);        /* 显示跟随 RAM（0xA5 为强制全亮） */
    OLED_WriteCommand(0xA6);        /* 正常显示（0xA7 为反色） */
    OLED_WriteCommand(0xAF);        /* 开显示 */
}
```

`HAL_Delay(100)` 不可删：SSD1306 上电内部复位需时间，过早发命令不被接受。用 `HAL_Delay` 而非空循环，主频变更后仍有效。

#### 4.3.1 本项目实际写法：批量发送

利用控制字节 `0x00` 的 `Co=0` 语义（后续字节全按命令解析），23 条命令可塞进**一次 I2C 传输**：

```c
void OLED_Init(void)
{
	static const uint8_t seq[] = {
		0xAE,               /* 关显示 */
		0xD5, 0x80,         /* 时钟分频 */
		0xA8, 0x3F,         /* 复用率 = 64 行 */
		0xD3, 0x00,         /* 显示偏移 */
		0x40,               /* 起始行 = 0 */
		0xA1,               /* 段重映射：左右正常 */
		0xC8,               /* COM 反向：上下正常 */
		0xDA, 0x12,         /* COM 引脚配置 */
		0x81, 0xCF,         /* 对比度 */
		0xD9, 0xF1,         /* 预充电周期 */
		0xDB, 0x30,         /* VCOMH */
		0xA4,               /* 显示跟随 RAM */
		0xA6,               /* 正常显示 */
		0x8D, 0x14,         /* 电荷泵开 */
		0xAF                /* 开显示 */
	};

	uint8_t buf[1 + sizeof(seq)];
	uint8_t i;

	HAL_Delay(100);

	buf[0] = OLED_CTRL_CMD;                 /* 0x00：后续全是命令 */
	for (i = 0; i < sizeof(seq); i++)
	{
		buf[1 + i] = seq[i];
	}

	HAL_I2C_Master_Transmit(OLED_I2C, OLED_I2C_ADDR, buf, sizeof(buf), OLED_TIMEOUT);
}
```

| | 逐条发送（4.3） | 批量发送（实际采用） |
| --- | --- | --- |
| I2C 事务次数 | 23 次 | **1 次** |
| 耗时 | ≈ 5.3 ms | ≈ **2.2 ms** |
| 代码行数 | 46 行 | 27 行 |
| 单步调试 | 可逐条设断点 | 只能断在传输前 |

**权衡**：调试期用逐条（便于定位哪条命令出错），定型后用批量。批量版若出问题，必须退回逐条才能排查——这是它的隐性成本。

> 若上电瞬间闪一下或开头偏暗，是电荷泵升压未完成所致：把传输拆到 `0x8D, 0x14` 为止，`HAL_Delay(10)` 后再单独发 `0xAF`。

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

#### 4.8 与江科大源码的对照（2026-12-02 核对）

参考源码：`D:\文档\文献\stm32入门\程序源码\程序源码\STM32Project-无注释版\1-4 OLED驱动函数模块\4针脚I2C版本`

**该版本是软件 I2C**，不可直接移植：

```c
#define OLED_W_SCL(x)   GPIO_WriteBit(GPIOB, GPIO_Pin_8, (BitAction)(x))
#define OLED_W_SDA(x)   GPIO_WriteBit(GPIOB, GPIO_Pin_9, (BitAction)(x))
```

| 判据 | 江科大 | 本项目 |
| --- | --- | --- |
| 引脚 | PB8 / PB9 | PB6 / PB7（I2C1 硬件脚） |
| 引脚模式 | `GPIO_Mode_Out_OD` | `GPIO_MODE_AF_OD`（多 AF） |
| 电平控制 | `GPIO_WriteBit` | I2C 外设自动 |
| 起始/停止 | `OLED_I2C_Start()` 手动摆时序 | `HAL_I2C_Master_Transmit` 自动生成 |
| 库 | SPL（`stm32f10x.h`） | HAL |

> **为什么江科大用 PB8/PB9（2026-12-02 由用户更正）**：并非为了避开 I2C1 硬件脚，而是因为 **PB6/PB7 已被占用作 OLED 模块的 VCC 与 GND**（用 GPIO 推挽输出供电）。判断其为软件 I2C 的依据是代码特征——`GPIO_WriteBit` + `GPIO_Mode_Out_OD` + 手动摆起始/停止时序，与引脚选择无关。

#### 4.8.1 为什么 AF 模式下软件控制不了引脚

一个引脚末端只有一个输出驱动器，但有两个候选「发号者」：**ODR 寄存器**（软件写）与**片上外设**（如 I2C1）。两者之间有一个选择器，由 `GPIOx_CRL` / `GPIOx_CRH` 的模式位控制。

| HAL 宏 | 选择器选谁 | 谁能控制电平 |
| --- | --- | --- |
| `GPIO_MODE_OUTPUT_PP` | ODR | 软件（推挽，可主动输出高/低） |
| `GPIO_MODE_OUTPUT_OD` | ODR | 软件（开漏，只能拉低） |
| `GPIO_MODE_AF_PP` | 外设 | 外设 |
| `GPIO_MODE_AF_OD` | 外设 | 外设 |

本项目用 `GPIO_MODE_AF_OD`，即 PB6/PB7 的电平完全由 I2C1 外设决定。

调用 `HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET)` 时，HAL 只是把 `GPIOB->ODR` 的 bit6 置 1，但选择器已断开 ODR 那一路，**信号走不到引脚**。寄存器值变了、不报错、引脚无反应——最隐蔽的一类 bug。

> `HAL_GPIO_ReadPin` 仍然有效：输入的 `IDR` 寄存器从引脚**直接采样**，不经过该选择器。这就是「AF 模式下只读不写」的原因。

**为什么这样设计**：I2C 标准模式 1 bit = 10 µs。软件循环翻转引脚会被中断打断、受编译优化和主频影响；硬件外设用计数器分频，误差在几十纳秒级且不受 CPU 影响。**把引脚交给外设，是把时序准确性交给硬件。**

**「被外设占用」的确切含义**：引脚可选功能由芯片内部硬连线固定（见数据手册 Pin Definitions 表）。F103 的 PB6 = 普通GPIO / I2C1_SCL / USART1_TX(重映射) / TIM4_CH1。一个引脚同一时刻**只能选一个功能**。在 CubeMX 里把 PB6 定为 `I2C1_SCL` 的那一刻，它就不再是能随便读写的普通引脚，也**不能再**用于给 OLED 供电。

#### 4.8.2 软件 I2C 与硬件 I2C 的取舍

**本质**：软件 I2C 由 CPU 逐位翻转引脚自己当时钟；硬件 I2C 由外设状态机产生全部波形。

| 维度 | 软件 I2C | 硬件 I2C |
| --- | --- | --- |
| 波形产生者 | CPU | I2C 外设 |
| 可用引脚 | **任意两个 GPIO** | 固定引脚（或重映射） |
| 引脚模式 | `OUTPUT_OD` | `AF_OD` |
| 实现代码量 | 200+ 行（Start/Stop/SendByte/RecvByte/ACK） | 0 行（HAL 已提供） |
| 时钟精度 | 受中断、编译优化、主频影响，抖动 µs 级 | 硬件分频，误差 ns 级 |
| 速度上限 | 实测一般 50~100 kHz，难上 400k | 100k / 400k 稳定 |
| 速率调整 | 改循环/加延时，需重调 | 改 `ClockSpeed` 一个数字 |
| 时钟同步/仲裁 | 自行实现 | 外设自动处理 |
| 错误检测 | 自行编写（ACK 判定、超时） | 自动置位 BERR/ARLO/AF |
| CPU 占用（阻塞式） | 逐位参与，无法释放 | 等标志空转，**同样无法释放** |
| CPU 占用（中断/DMA） | 极难实现 | **完全释放** |
| 调试 | 逻辑分析仪看波形直观 | 出错时状态机为黑盒 |

**常见误解：硬件 I2C「省 CPU」——不准确。** 阻塞式 `HAL_I2C_Master_Transmit` 内部是 `while` 等标志，占用率与软件 I2C 相近。硬件 I2C 的真正价值在于：① 精度不受中断影响；② 速度上限更高；③ 自动错误检测；④ 代码量从 200 行降到 0 行。**「省 CPU」需靠中断或 DMA 模式才能实现。**

**STM32F1 硬件 I2C 的已知缺陷（ES096 勘误）**：

1. **BUSY 位卡死** —— 总线异常后 `I2C_FLAG_BUSY` 持续为 1 且不自清，外设拒绝产生起始信号，`HAL_I2C_Master_Transmit` 在内部死等直到 timeout
2. **状态机死锁** —— 某些边界情况下（SDA 被从机拉住、时钟被拉低）进入不可恢复状态，只能靠 `__HAL_RCC_I2C1_FORCE_RESET()` 硬复位

因这些问题，F1 的 I2C 被戏称「STM32 最难用的外设」，不少团队在 F1 上宁可自写软件 I2C。

> **实用判据**：若程序卡在 `HAL_I2C_Master_Transmit` 出不来，**先断电重上电**。断电即恢复 → 芯片外设状态问题，非代码错误。这正是第 2 步强调「绝不用 `HAL_MAX_DELAY`」的原因：有 timeout 至少能返回错误，而非永久卡死。

**选型建议**

- 软件 I2C：引脚冲突、需多组独立总线（多设备同地址）、芯片硬件 I2C 有坑（F1 典型）、需非标准时序、教学演示
- 硬件 I2C：高速率（400 kHz+）、需中断/DMA 释放 CPU、引脚充足且外设可靠（F4/L4/G0/G4）、产品级项目

本项目选硬件 I2C 的理由：完成「协议 → 外设」的认知闭环；`OLED.c` 无 200 行时序代码干扰显示逻辑；后续可平滑升级到 DMA（92 ms → 接近零）。若踩到 F1 的 BUSY 卡死，可用「9 个时钟脉冲」总线恢复法——软件 I2C 的知识反向救硬件 I2C。

#### 4.8.3 GPIO 供电的引脚模式（江科大接法）

若用 GPIO 给 OLED 供电，引脚模式必须区分：

| 用途 | 引脚 | 模式 | 原因 |
| --- | --- | --- | --- |
| 供电 VCC | PB6 | `GPIO_Mode_Out_PP` 推挽 | 需主动输出高电平并供出电流 |
| 供电 GND | PB7 | `GPIO_Mode_Out_PP` 推挽 | 需主动拉低并吸收电流 |
| I2C SCL / SDA | PB8 / PB9 | `GPIO_Mode_Out_OD` 开漏 | 需可被从机拉低（线与） |

若供电脚误配为开漏，输出高电平时呈高阻态，等于未接电源，**屏幕完全不亮**。两个宏仅差两个字母（`PP`/`OD`），是高频错误点。

GPIO 供电的边界：F103 单脚连续电流上限 25 mA，SSD1306 模块工作约 10~20 mA，全屏点亮时接近上限；GPIO 输出级内阻数十欧姆，带载有压降，实际到屏幕约 3.0~3.1 V。**能工作但供电余量很薄**，属教学演示的将就做法，实际产品应直接从 3.3 V 电源轨取电。

上电顺序应**先接 GND 再上 VCC**；反接时 VCC 已带电而 GND 悬空，电流会经信号线（SDA/SCL）寻找回路，可能损坏芯片。

#### 4.8.4 可复用性对照

| 江科大函数 | 本项目 | 能否直接抄 |
| --- | --- | --- |
| `OLED_W_SCL` / `OLED_W_SDA` | 无对应物 | ❌ 软件 I2C 专用 |
| `OLED_I2C_Init` / `Start` / `Stop` / `SendByte` | `HAL_I2C_Master_Transmit` 一行 | ❌ |
| `OLED_WriteCommand` | 同名 | ✅ 5 行换成 1 行 |
| `OLED_WriteData` | 同名 | ✅ 同上 |
| `OLED_Init` 命令表 | 同名 | ✅ 去 `0x20` 后完全一致 |
| `OLED_SetCursor` | 待写（第 5 步） | ✅ 原样 |
| `OLED_Clear` | 待写（第 5 步） | ✅ 原样 |
| `OLED_ShowChar` 及后续 | 待写（第 6、7 步） | ✅ 原样 |

**结论：从 `OLED_SetCursor` 起全部可原样沿用。需自己实现的只有 I2C 传输层，而那部分本项目已用两行 HAL 调用完成。**

> 对比中发现：江科大 `OLED.h` 使用了 `uint8_t` 却未 `#include <stdint.h>`，依赖调用方先包含 `stm32f10x.h`。本项目的 `OLED.h` 自带 `stdint.h`，不依赖包含顺序，更健壮。

> `OLED_Init()` 末尾未清屏时，屏幕可能显示随机噪点/雪花——这是 GDDRAM 上电内容不确定所致，**恰恰证明初始化成功**（电荷泵与显示已开启）。真正的清屏需第 5 步的 `OLED_SetCursor` 才能完成。

### 第 5 步 · 显存模型：页与列 ✅（2026-12-02）

#### 5.1 显存不是按行排列的

128×64 像素 = 8192 点 = 1024 字节。但布局**不是**「一个字节 = 横向 8 像素」，而是**纵向切块**：

- 屏幕按高度切成 **8 页**（Page），每页 **8 行像素**
- 每页 **128 列**
- 每列一个字节 = **纵向 8 个像素**
- **bit0 = 页内最上一行，bit7 = 最下一行**

#### 5.2 坐标是三元组

| 参数 | 范围 | 含义 |
| --- | --- | --- |
| X | 0~127 | 列号（横向） |
| Y | **0~7** | **页号，不是像素行** |
| bit | 0~7 | 页内行，由写入字节的哪一位决定 |

像素坐标换算：

```c
col  = px;
page = py / 8;
bit  = py % 8;
```

> **`Y` 最大只到 7。** 若写 `OLED_SetCursor(20, 30)`，则 `0xB0 | 20` = `0xB4`，页号错、bit 位被污染，位置完全乱掉。这是最高频错误。

#### 5.3 设光标的三条命令

```c
void OLED_SetCursor(uint8_t Y, uint8_t X)
{
	OLED_WriteCommand(0xB0 | Y);                    /* 页地址 0~7 */
	OLED_WriteCommand(0x10 | ((X & 0xF0) >> 4));    /* 列地址 高 4 位 */
	OLED_WriteCommand(0x00 | (X & 0x0F));           /* 列地址 低 4 位 */
}
```

**为什么列地址要拆两条**：SSD1306 命令编码为「高 4 位命令码 + 低 4 位参数」，没有「一条命令带完整字节参数」的机制。

| 命令码 | 含义 |
| --- | --- |
| `0x00 ~ 0x0F` | 列地址**低** 4 位 |
| `0x10 ~ 0x1F` | 列地址**高** 4 位 |
| `0xB0 ~ 0xB7` | 页地址 |

例：X = 100 (`0x64`) → 发 `0x10 | 0x06 = 0x16`，再发 `0x00 | 0x04 = 0x04`。

#### 5.4 写入自动递增，但页不变

页寻址模式下每写一字节，**列地址自动 +1**；到 127 后**回绕到 0，页不变**。

所以连续写 128 个字节刚好填满一页，第 129 个会覆盖该页开头。**换页必须重发 `0xB0 | Y`。**

```c
void OLED_Clear(void)
{
	uint8_t i, j;
	for (j = 0; j < 8; j++)
	{
		OLED_SetCursor(j, 0);
		for (i = 0; i < 128; i++)
		{
			OLED_WriteData(0x00);
		}
	}
}
```

#### 5.5 验证函数：确认 bit 序

```c
void OLED_Test(uint8_t dat)
{
	uint8_t i, j;
	for (j = 0; j < 8; j++)
	{
		OLED_SetCursor(j, 0);
		for (i = 0; i < 128; i++)
		{
			OLED_WriteData(dat);
		}
	}
}
```

| 传入 | 预期 | 说明 |
| --- | --- | --- |
| `0x00` | 全黑 | 清屏 |
| `0xFF` | 全白 | 整屏点亮 |
| **`0x0F`** | **每页上半亮、下半黑** | **验证 bit0 在上** |
| `0xF0` | 每页下半亮、上半黑 | 对照 |
| `0xAA` | 全屏隔行亮 | 位序细节 |

若 `0x0F` 显示为下半亮，说明 bit 序反了或 `0xC8` 上下翻转未设对。

**`0x0F` 到底该看到几条？** 每个字节管一页内纵向 8 像素，`0x0F` 使每页「上 4 行亮、下 4 行黑」。128×64 共 8 页，因此：

```
行 0~3    亮   ← 页 0         行 32~35  亮   ← 页 4
行 4~7    黑                  行 36~39  黑
行 8~11   亮   ← 页 1         行 40~43  亮   ← 页 5
行 12~15  黑                  行 44~47  黑
行 16~19  亮   ← 页 2         行 48~51  亮   ← 页 6
行 20~23  黑                  行 52~55  黑
行 24~27  亮   ← 页 3         行 56~59  亮   ← 页 7
行 28~31  黑                  行 60~63  黑
```

**8 条亮纹 + 8 条暗纹 = 16 条，每条仅 4 像素高**，视觉上是密集细横纹。

**更可靠的判据**：屏幕最顶上那一条（行 0~3）是否**亮**。亮 → bit0 在页内最上方，位序与方向均正确；若首条为黑 → bit 序反了或 `0xC8` 误设为 `0xC0`。

> 若只看到 **4 条亮纹**（共 8 条），说明屏实为 **128×32**，需改初始化表两处：`0xA8, 0x1F`（复用率 32 行）与 `0xDA, 0x02`。

耗时 1024 × 90 µs ≈ **92 ms**，屏幕会从上往下「刷」一遍。

#### 5.6 为什么只能按整字节写

一个字节管 8 个像素，改单个点必须「读原字节 → 改一位 → 写回」。SSD1306 虽支持读显存，但多数模块 SDA 单向、读不回来。**因此几乎所有 OLED 库都回避「画点」，只做整字节写入。**

字体必须是 8 的倍数宽 —— 8×16 字符恰好是「8 列 × 2 页」，每字节一列，无需读-改-写：

```c
OLED_SetCursor((Line-1)*2,     (Column-1)*8);   /* 上半页 */
for (i = 0; i < 8; i++) OLED_WriteData(OLED_F8x16[ch - ' '][i]);

OLED_SetCursor((Line-1)*2 + 1, (Column-1)*8);   /* 下半页 */
for (i = 0; i < 8; i++) OLED_WriteData(OLED_F8x16[ch - ' '][i + 8]);
```

128×64 可容纳 **16 列 × 4 行**字符。

#### 5.7 四个高频错误

| 错误 | 现象 |
| --- | --- |
| `Y` 传 0~63 的像素行 | 内容跳到错误页，或不显示 |
| 只发列地址低 4 位 | X < 16 正常，X ≥ 16 位置全错 |
| 换页忘记重设光标 | 内容全堆在同一页互相覆盖 |
| bit 序当作 bit7 在上 | 字符看似上下翻转，实为字节内像素反向 |

### 第 6 步 · 字库与显示字符 ✅（2026-12-03）

#### 6.1 字库结构

```c
const uint8_t OLED_F8x16[][16] = { ... };
```

二维数组，**95 行 × 16 列**，覆盖 ASCII `0x20`（空格）到 `0x7E`（`~`）共 95 个可打印字符。

```c
索引 = 字符 ASCII 码 - 32      // 代码写作 Char - ' '
```

| 字符 | ASCII | `Char - ' '` | 下标 |
| --- | --- | --- | --- |
| 空格 | 0x20 | 0 | 0 |
| `!` | 0x21 | 1 | 1 |
| `A` | 0x41 | 33 | 33 |
| `a` | 0x61 | 65 | 65 |
| `~` | 0x7E | 94 | 94 |

#### 6.2 每字符 16 字节的分布

8 宽 × 16 高 = 128 像素 = 16 字节。但**一页只有 8 行**，故必然跨两页：

- `[0] ~ [7]` → 上半页（页 N）的 8 列
- `[8] ~ [15]` → 下半页（页 N+1）的 8 列
- 每字节 = 一列纵向 8 像素，bit0 在最上

#### 6.3 代码

`OLED.h`：

```c
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char);
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String);
```

`OLED.c`：

```c
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char)
{
	uint8_t i;

	/* 越界保护：字库仅 95 项，越界会读到数组外的 Flash */
	if (Char < ' ' || Char > '~')
	{
		return;
	}

	/* 上半页 */
	OLED_SetCursor((Line - 1) * 2, (Column - 1) * 8);
	for (i = 0; i < 8; i++)
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i]);
	}

	/* 下半页 */
	OLED_SetCursor((Line - 1) * 2 + 1, (Column - 1) * 8);
	for (i = 0; i < 8; i++)
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i + 8]);
	}
}

void OLED_ShowString(uint8_t Line, uint8_t Column, char *String)
{
	uint8_t i;

	for (i = 0; String[i] != '\0'; i++)
	{
		OLED_ShowChar(Line, Column + i, String[i]);
	}
}
```

`main.c`：

```c
OLED_Init();
OLED_Clear();
OLED_ShowString(1, 1, "Hello");
OLED_ShowString(2, 1, "STM32 HAL");
OLED_ShowString(3, 1, "OLED OK!");
```

#### 6.4 三个坐标要点

**① `Line` 为 1~4，`Column` 为 1~16**（江科大约定，从 1 起算）

```c
(Line - 1) * 2      /* Line=1→页0, 2→页2, 3→页4, 4→页6 */
(Column - 1) * 8    /* Column=1→列0, 2→列8 */
```

每行占 2 页（字符高 16 像素），故页号为 `(Line-1)*2`，**不是** `Line-1`。

**② 传 `Line = 0` 会导致无符号回绕**

`uint8_t` 下 `(0-1)*2` = `255*2` 截断为 `254`，`0xB0|254 = 0xFE` 是无效命令，内容出现在不可预期的位置。江科大原代码无此检查；变量控制坐标时须先判范围。

**③ `ShowString` 不自动换行**

`Column + i` 持续累加，超过 16 时 `(Column-1)*8` 超过 127，列地址越界。

#### 6.5 越界保护的必要性

`if (Char < ' ' || Char > '~') return;` 拦截两类危险输入：

- **中文**（GBK 每字节 0x81~0xFE）：`Char - ' '` 得 100~200+，**读到数组外**
- **负数**（`char` 有符号，0x80 以上为负）：同样越界

越界读不会崩，但会向显存写入随机字节，显示鬼画符。加保护后非法字符直接跳过——比乱码易判断。**此为对江科大原代码的补充。**

#### 6.6 实测（2026-12-03）

`OLED_Init()` → `OLED_Clear()` → 三行 `OLED_ShowString()`，屏幕正确显示：

```
Hello
STM32 HAL
OLED OK!
```

**复核结论**：8 个函数签名与 `OLED.h` 声明一致；页号 `(Line-1)*2` 与 `+1` 计算正确；字库索引 `[i]` / `[i+8]` 正确；越界保护生效；`main` 调用顺序正确（Init 后必须 Clear，否则随机显存与文字混杂）。

**遗留小问题**（不影响功能）：

| 问题 | 影响 |
| --- | --- |
| `OLED_SetCursor` 的 Doxygen 注释把 `@param X` 写在 `@param Y` 之前，与签名 `(Y, X)` 相反 | 照注释调用会传反 |
| `OLED_ShowChar` 未校验 `Line` / `Column` 范围 | 用变量控制坐标时，`Line=0` 会无符号回绕成页号 254 |
| `OLED_Clear()` 与 `OLED_Test(0x00)` 逻辑完全相同 | 可让前者调用后者，省 12 行 |

#### 6.7 失败对照

| 现象 | 原因 |
| --- | --- |
| 字符上下颠倒 | 字库取模方向不符（需 bit0 在上），或 `0xC8` 误设 `0xC0` |
| 字符左右镜像 | `0xA1` 误设 `0xA0` |
| 只显示上半截，下半空白 | 第二次 `SetCursor` 页号漏 `+1` |
| 字符互相覆盖 | `ShowString` 漏 `Column + i` |
| 鬼画符、杂乱图案 | 索引越界（未加保护或传了中文） |
| 文字落在第 3、5 行 | `Line` 用了 0 起始，或漏乘 2 |

### 第 7 步 · 接口封装：显示数字 ✅（2026-12-03）

#### 7.1 核心：除法取位

`ShowString` 只收字符串，整数要拆成字符。取第 k 位（从高位数）：

```c
位值 = Number / 10^(Length-1-k) % 10
```

先**除**砍掉低位，再**取模**取个位。以 `1234`、`Length=4` 为例：

```
1234 / 1000 % 10 = 1
1234 /  100 % 10 = 2
1234 /   10 % 10 = 3
1234 /    1 % 10 = 4
```

十六进制把 10 换 16，二进制换 2 —— **三个函数共用一套逻辑，只改进制**。

#### 7.2 乘方辅助函数

```c
static uint32_t OLED_Pow(uint32_t X, uint32_t Y)
{
	uint32_t Result = 1;

	while (Y > 0)
	{
		Result *= X;
		Y--;
	}
	return Result;
}
```

`static` 表示内部辅助函数，不对外暴露。用 `while (Y > 0)` 而非 `while (Y--)`，后者在 `Y=0` 时会把 `Y` 递减成 `0xFFFFFFFF`（虽然对局部副本无害，但习惯上避免）。

#### 7.3 四个函数

```c
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;

	for (i = 0; i < Length; i++)
	{
		OLED_ShowChar(Line, Column + i, Number / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length)
{
	uint8_t i;
	uint32_t Abs;

	if (Number >= 0)
	{
		OLED_ShowChar(Line, Column, '+');
		Abs = (uint32_t)Number;
	}
	else
	{
		OLED_ShowChar(Line, Column, '-');
		Abs = (uint32_t)(-Number);
	}

	for (i = 0; i < Length; i++)
	{
		OLED_ShowChar(Line, Column + i + 1, Abs / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;
	uint8_t Digit;

	for (i = 0; i < Length; i++)
	{
		Digit = Number / OLED_Pow(16, Length - i - 1) % 16;

		if (Digit < 10)
		{
			OLED_ShowChar(Line, Column + i, Digit + '0');
		}
		else
		{
			OLED_ShowChar(Line, Column + i, Digit - 10 + 'A');
		}
	}
}

void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;

	for (i = 0; i < Length; i++)
	{
		OLED_ShowChar(Line, Column + i, Number / OLED_Pow(2, Length - i - 1) % 2 + '0');
	}
}
```

`ShowSignedNum` 的符号占 `Column`，数字从 `Column+1` 起，**总宽度是 `Length+1`**。

#### 7.4 `Length` 静默截断（最高频 bug）

`OLED_ShowNum(1, 1, 1234, 3)` 显示 **`234`** —— 最高位被丢弃，**不报错、不警告**。

因为 `Length=3` 只循环 3 次，算出的是百/十/个位。

| `Length` 与实际位数 | 结果 |
| --- | --- |
| 小于 | 高位截断，静默出错 |
| 等于 | 正确 |
| 大于 | 补前导 0，如 `001234` |

**接 ADC 时尤其要注意**：12 位 ADC 最大 4095（4 位），给 `Length=3` 会吃掉千位。宁可给大。

#### 7.5 为什么不直接用 `sprintf`

```c
char buf[8];
sprintf(buf, "%d", num);
OLED_ShowString(1, 1, buf);
```

| | 手写拆位 | `sprintf` |
| --- | --- | --- |
| 代码量 | ~40 行 | 3 行 |
| Flash | ~300 字节 | **+6~10 KB**（链入 printf 引擎） |
| 风险 | 无 | `buf` 过小会**栈溢出**，`sprintf` 不检查长度 |

F103C8 仅 64 KB Flash，10 KB 不可忽略。**学习阶段手写以理解原理，产品阶段再权衡。** 裸机上应使用 `snprintf(buf, sizeof(buf), ...)`，它会截断而非溢出。

#### 7.6 实测（2026-12-03）

```c
OLED_Init();
OLED_Clear();
OLED_ShowString(1, 1, "Num:");  OLED_ShowNum(1, 6, 1234, 4);
OLED_ShowString(2, 1, "Sgn:");  OLED_ShowSignedNum(2, 6, -567, 3);
OLED_ShowString(3, 1, "Hex:");  OLED_ShowHexNum(3, 6, 0xABCD, 4);
OLED_ShowString(4, 1, "Bin:");  OLED_ShowBinNum(4, 6, 0x0A, 8);
```

显示正确：

```
Num:1234
Sgn:-567
Hex:ABCD
Bin:00001010
```

**已知的理论边界**（不影响使用）：

- `ShowSignedNum` 在 `Number == INT32_MIN` 时 `-Number` 属有符号溢出（UB）。ARM 补码下实际结果正确。
- `OLED_Pow` 十进制 `Length > 10` 时溢出；二进制 `Length > 32` 时溢出。

#### 7.7 完整 API 速查

| 层 | 函数 | 说明 |
| --- | --- | --- |
| 传输 | `OLED_WriteCommand(cmd)` | 发一条命令（控制字节 0x00） |
| 传输 | `OLED_WriteData(dat)` | 发一个显存字节（控制字节 0x40） |
| 初始化 | `OLED_Init()` | 23 条命令批量发送，含 100 ms 上电延时 |
| 定位 | `OLED_SetCursor(Y, X)` | **Y = 页 0~7，X = 列 0~127** |
| 定位 | `OLED_Clear()` | 清屏，等价 `OLED_Test(0x00)` |
| 调试 | `OLED_Test(dat)` | 整屏填充，`0x0F` 可验证 bit 序 |
| 字符 | `OLED_ShowChar(Line, Col, ch)` | **Line 1~4，Col 1~16**，自动越界保护 |
| 字符 | `OLED_ShowString(Line, Col, *str)` | 不自动换行，超长静默截断 |
| 数字 | `OLED_ShowNum(Line, Col, n, len)` | 十进制无符号 |
| 数字 | `OLED_ShowSignedNum(...)` | 十进制带符号，宽度 `len+1` |
| 数字 | `OLED_ShowHexNum(...)` | 十六进制大写 |
| 数字 | `OLED_ShowBinNum(...)` | 二进制 |

**坐标系有两套，不要混**：

- `OLED_SetCursor` 用**物理坐标**：Y = 页号 0~7，X = 列号 0~127
- `OLED_ShowChar` 及以上用**逻辑坐标**：Line = 行号 **1~4**，Column = 字符列 **1~16**

`ShowChar` 内部换算：`页号 = (Line-1)*2`，`列号 = (Column-1)*8`。

---

## 6. CubeMX 配置核对与时钟调整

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

### 时钟调整：已完成（2026-12-01，为后续 ADC 铺路）

**决定：把 8 MHz HSI 改成 72 MHz（HSE + PLL ×9）。** 对 OLED 本身没收益（瓶颈在 I2C 的 92 ms），但后续要学 ADC，主频直接决定 ADC 时钟上限。

F103 的 ADC 时钟上限 **14 MHz**，来源是 PCLK2 经 ÷2/÷4/÷6/÷8 分频：

| 主频 | PCLK2 | ADC 预分频 | ADC 时钟 | 一次 12 位转换（14 周期） | 理论采样率 |
| --- | --- | --- | --- | --- | --- |
| 8 MHz | 8 MHz | ÷2 | 4 MHz | 3.5 µs | ≈ 286 kSPS |
| 72 MHz | 72 MHz | ÷6 | 12 MHz | 1.17 µs | ≈ 857 kSPS |

差 3 倍。8 MHz 下想验证「采样率」「转换时间」这类概念会处处撞墙。

改主频的成本随代码量增长：当时 `OLED.c` 还是空文件，零返工；若等第 4 步写完带延时的初始化序列再改，就要逐个核对。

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
