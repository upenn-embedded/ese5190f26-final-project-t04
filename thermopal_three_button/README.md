# ThermoPal 三按钮正式固件

ATmega328PB Xplained Mini（16 MHz）上的独立固件入口。实现双 NTC、ST7735、MODE、SET、START/CANCEL，以及 HEATING 和 COOLING 两种闭环控制。上电从 HEATING / OFF 开始，目标温度为空。

## 在 MPLAB X 中编译并烧录

打开已有的 `5190-final.X` 项目，将它设为主项目，连接 ATmega328PB Xplained Mini，然后点击 **Make and Program Device**。项目以本目录的 `main.c` 为唯一程序入口，同时编译其他模块和仓库根目录的 `temperature.c`、`safety.c`、`timebase.c`、`uart.c`。MPLAB X 自动生成并烧录固件，无需手动选择编译产物。

项目使用 XC8、16 MHz 时钟。MPLAB X 默认编译 **12 V 有 H 桥版**。编译 **3 V 无桥台架版**时，在 XC8 的预处理器宏中设置 `THERMOPAL_BENCH_NO_BRIDGE=1`。两种配置都把 `THERMOPAL_POWER_STAGE` 保持为 1。

- **3 V 无桥台架**：TEC 直接接在 K1 后，先核对 TEC 极性与屏幕所选模式一致。到目标后释放 K1 并锁存 `BRIDGE FAULT`。
- **12 V 有桥整机**：K1 给 H 桥供电，固件读取 DIAGA/DIAGB，PWM 控制 TEC。到目标后按现有回差继续维持。接 TEC 前用限流电源和假负载确认极性、供电和断电。

两种配置的 VIN 门限见 `board.h`。上电前核对接法，台架确认 PC2 实读和两路温度传感器读数。

在 Windows 仓库根目录选择配置。以下命令只编译：

```bat
.\thermopal_three_button\build.cmd bench-no-bridge
.\thermopal_three_button\build.cmd product-hbridge
```

输出为 `thermopal-bench-no-bridge.hex` 或 `thermopal-product-hbridge.hex`，都在本目录。若编译器安装路径不同，在终端设置 `THERMOPAL_XC8` 和 `THERMOPAL_DFP`。

## 按钮与状态

| 当前状态 | MODE | SET | START/CANCEL |
| --- | --- | --- | --- |
| OFF | 切换加热和制冷，清除目标 | 每次有效按下前进一档 | 有目标且通过启动检查后开始 |
| RUNNING | 忽略 | 忽略 | 停止驱动，返回 OFF，保留模式和目标 |
| FAULT | 清除故障并立即回到 OFF，启动时重新检查 | 故障发生后重新按下并保持 2 s，条件满足才回到 OFF | 忽略 |

按下与释放都需稳定 20 ms。一个按住动作只选一次温度。如果多个按键在同一轮消抖完成，待机优先处理 MODE，其次 SET，最后 START。运行期间 CANCEL 优先，故障先于按键处理。清除故障和取消都需要再按一次 START 才能重新运行。

```mermaid
stateDiagram-v2
    [*] --> OFF
    OFF --> RUNNING: START 且通过检查
    RUNNING --> RUNNING: 有桥版到温后继续维持
    RUNNING --> FAULT: 无桥台架到温
    RUNNING --> OFF: CANCEL
    OFF --> FAULT: 检出故障
    RUNNING --> FAULT: 检出故障
    FAULT --> OFF: 按 MODE 直接清除，或长按 SET 且恢复检查通过
```

## 选温与闭环

第一次 SET 取最近一次有效的 PLATE 温度。加热向上取整到 5°C，制冷向下取整，恰好在整档时使用当前温度。后续 SET 以首次温度为固定循环起点，读数变化不会重设起点。温度无效或 PLATE 不在 0–50°C 时禁止选温或启动。

| 首次按 SET 时的 PLATE | HEATING | COOLING |
| --- | --- | --- |
| 20°C | 20 → 25 → 30 → 35 → 40 → 45 → 50 → 20 | 20 → 15 → 10 → 5 → 0 → 20 |
| 34°C | 35 → 40 → 45 → 50 → 35 | 30 → 25 → 20 → 15 → 10 → 5 → 0 → 30 |

控制以 PLATE 为反馈，每 50 ms 更新。有桥版到达目标时停止 PWM，温度向需要加热或制冷的方向偏离 0.5°C 时自动恢复。无桥台架在实际达到或越过目标时释放 K1。若按 START 时已达到目标，无桥台架不会吸合 K1。当偏差在 ±0.5°C 内，LCD 可以显示 `AT TARGET`，主状态仍是 RUNNING。即使目标无法达到，也继续在当前模式下控制，直到取消或遇到保护条件。0°C 是可选档位，PLATE 或 FIN 降到 18°C 时会停止驱动并锁存 FAULT。

## 奶蛙显示

右侧显示 64×80 的奶蛙。左侧用大字显示当前板面温度，下面列出目标温度、FIN 散热片温度和 MODE。底部整行显示状态及故障原因。

- 待机时约每 8 秒眨一次眼。MODE 或目标温度变更时短暂显示托腮。
- 功率级就绪后，加热拍一次肚皮并显示热浪，制冷缩肩轻抖两次并显示雪花。两种模式的渐变只覆盖上半部，底部保留原来的黄色。
- 每次运行首次到温时举手庆祝一次。FAULT 显示定格姿态、琥珀色警示图标和原有故障原因。

九张 32×40、4-bit 姿态连同三套 RGB565 色表占 5,856 字节。从 Flash 逐行放大两倍，不需要整屏帧缓冲。冷热只替换上半身的皮肤色阶，眼睛和肚皮保留原色。等待功率级时保持普通配色。

源图是基于 [Naiwa 动作素材](https://github.com/HanYang544/naiwa/tree/e5ff4428adaca1cfbdf90f26004951de290faa6e) 改编的 [ThermoPal 分镜](assets/naiwa-storyboard.png)。`naiwa_sprites.h` 已随固件提交。修改分镜后可用安装了 Pillow 的 Python 3 运行 `thermopal_three_button/make_naiwa_sprites.py` 重建。

## 接线

| 用途 | ATmega328PB 引脚 | 板上位置 |
| --- | --- | --- |
| Button 1: MODE | PD2 | J201-3 |
| Button 2: SET | PD3 | J201-4 |
| Button 3: START/CANCEL | PC4 | J200-9 |
| PLATE / FIN / VIN_SW | PC0 / PC1 / PC2 | J203-1 / J203-2 / J203-3 |
| TFT 1 CS | PB2 | J200-3 |
| 风扇 MOSFET 控制信号 | PC5 | J200-10 |
| TFT 1 MOSI (SPI0) / SCK (SPI0) | PB3 / PB5 | J200-4 / J200-6 |
| TFT 1 D/C | PC3 | J203-4 |
| TFT RESET / LITE | 板上 RESET / 显示背光电源 | J204-5 / 按现有显示模组接线 |
| RUN / PWM | PB0 / PB1 | J200-1 / J200-2 |
| INA / INB | PD4 / PD5 | J201-5 / J201-6 |
| DIAGA / DIAGB | PD6 / PD7 | J201-7 / J201-8 |
| UART RX / TX | PD0 / PD1 | J201-1 / J201-2 |

三个按钮均为常开瞬时开关，一端接相应引脚，一端接 GND。固件启用内部上拉。PB4 同时是 ISP MISO，保留给编程接口。目前只连接 TFT 1（CS 为 PB2），所有显示内容都在这块屏上；PC5 用于风扇，不能同时接第二块 TFT 的 CS 或 I²C0 的 SCL。TFT 1 使用 SPI0 只写，软件复位，采用 160×128 横屏。若实际模组有偏移或色序不同，在 `board.h` 调整 `TFT_X_OFFSET`、`TFT_Y_OFFSET` 和 `TFT_MADCTL`。仓库内的 `testLCD.c` 引用了未提交的课程显示库，当前固件使用本目录的 SPI 显示代码。

## 功率保护

- START 先检查温度和换向条件，接通继电器后等待 VIN_SW 建立。有桥版检查两路 DIAG 后允许 PWM。无桥台架用 K1 直接驱动 TEC。16 MHz 下 Timer1 输出 10 kHz，默认逐步升到最多 20%。配置上限为 50%。占空比限制平均输出，台架仍须检查 TEC 导通脉冲电流。
- CANCEL、55°C 过温、18°C 冷端保护、双 NTC 无效、超时或电气故障会切断 PWM，清零方向输出并释放 RUN。两颗硬件温控开关串在继电器线圈回路，保持独立工作。软件通过 VIN_SW 观测回路断电。风扇由独立的 12 V 保护支路供电，PC5 只控制 MOSFET 栅极。START 通过检查后先开启风扇，再接通 K1。保持温度时风扇继续运行。TEC 停止后，确认 VIN_SW 已掉电且 FIN 有效并不高于 40°C 时，风扇关闭。FIN 读数无效时，已经启动的风扇保持运行。40°C 为待实测的初始散热阈值。
- 反向启动要求功率级关断至少 1 s，PLATE 和 FIN 都在 18–40°C 范围内，同时满足冷端保护。功率版复位后也使用这一门槛，因为上一方向未知。在有桥版，发生 VIN 或 DIAG 故障后，长按 SET 会在 PWM、INA、INB 保持低电平时验证继电器开关和诊断。无桥台架的到温故障通过现有复位条件后可返回 OFF，清除时 K1 保持断开。
- 台架用表核对 PC2 分压和 AVCC，记录断开及通电读数，然后按实测调整 `board.h` 中的 VIN ADC 阈值。用假负载确认极性后再接 TEC。有桥版若输出极性相反，调整 `TEC_HEAT_INA_HIGH`。驱动器的诊断上拉和接法见 [Pololu 1451](https://www.pololu.com/product/1451)。

## 代码与验证

| 文件 | 作用 |
| --- | --- |
| `buttons.c`、`settings.c`、`state_machine.c` | 消抖、选温、状态下的按钮规则 |
| `temp_control.c` | 温度滞回，产生同方向的功率需求 |
| `tec_driver.c`、`safety_monitor.c` | VIN_SW、H 桥、PWM、继电器、换向与保护 |
| `lcd.c` | 显示 CURRENT、TARGET、FIN、MODE、STATUS 和奶蛙动作；分段更新变化的内容 |
| `main.c`、`board.h` | 调度与板级配置；复用根目录的 ADC、NTC 标定、温度安全、Timer2 和 UART 初始化 |

UART 为 **9600、8N2**，每秒输出一行。温度单位为 0.01°C，`valid` 的位 0 为 PLATE、位 1 为 FIN。MODE 中 0 为加热、1 为制冷。状态 0 为 OFF、1 为 RUNNING、2 为 FAULT。`root_fault` 和 `extra_fault` 的位定义见 `../safety.h` 和 `safety_monitor.h`。

```text
T,plate,fin,valid,mode,state,target_or_minus1,duty,root_fault,extra_fault,vin_adc
```

| 测试 | 操作与预期 |
| --- | --- |
| USB 上电、选温及取消 | 观察初始 OFF 和空目标。用 20°C 或 34°C 的参考读数核对选温序列。长按 SET 只前进一档。先 START 再 SET 时应提示先设目标。正常 START 后按 MODE/SET 设置保持。CANCEL 后目标保留，重新 START 再次检查。 |
| 到温与偏离 | 在 USB 台架改变 PLATE 读数，核对共用回差。有桥版到温后 duty 归零，偏离 0.5°C 后恢复。无桥台架在目标前仍可运行，首次到达目标时确认 BRIDGE FAULT 与 K1 实际掉电。 |
| 显示及应答 | 测量 MODE/SET/START 按键到响应的延迟以及屏幕刷新时间，检查小于 200 ms、250 ms 的项目目标；UART 同时输出时重复测量。 |
| 假负载与换向 | 验证 RUN 接通后等待 VIN 后才有 PWM，示波器核对 10 kHz 及限幅。CANCEL 后切换模式，确认至少 1 s 且两处温度合规才允许反向。 |
| 故障与复位 | 在假负载下分别模拟 NTC 断线、过热、冷端越界、VIN 丢失及 DIAG 低电平。记录检测到 PWM/RUN 关断的间隔和负载实际掉电，核对 100 ms 输出命令目标；确认 RESET 或清故障后没有自动启动。 |

需求来源：[模块划分](https://chatgpt.com/s/t_6b00be0d16b8819199d94151954eb92f)、[三按钮温控](https://chatgpt.com/s/t_6b00b94d025881918a13476fbb8028ad)。
