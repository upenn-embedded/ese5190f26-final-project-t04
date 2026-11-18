# ThermoPal T04｜Sprint 2 搭建与分工

2026-11-18 · 组内施工版 · 以共享 BOM 的 F 列为接线基准

先做两套能继续用的电路：Yiran 搭 USB 控制板，Yuchen 搭 12 V 电源与保护线束，Qianya 同时把已有代码合成一份主程序。第一次合台只测三件事：两路真实测温、按键与双屏联动、保护链能切断负载。上一次的屏幕和按键证据直接复用。

- [共享 BOM 与引脚表](https://docs.google.com/spreadsheets/d/11kOpGOFjXiqWCVX3qactPIru6UwWZ-g0PfxNl2Kbuu0/edit#gid=253149064)
- [Google Docs 协作版](https://docs.google.com/document/d/1hjDRIotiEM2n385FF9i_U6vvwK9yjir6uJtLQBs52wQ/edit) · [GitHub 版本](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/docs/sprint-2-build-plan.md)
- [课程项目手册](https://docs.google.com/document/d/17jUNs98_-TAvaIJuj3ORlqEL54Mr2z-0nuQrpoW8yvw/edit) · [课程日程](https://docs.google.com/spreadsheets/d/1kTMOhlJQoHWKX41Ov7w8-TAQ5sWrGZcvn7qWxHbrTjA/edit#gid=24671963)

## 到 lab 后的前十分钟

三人用同一块 Xplained Mini 做最终集成，准备面包板、万用表、限流台式电源、额定电阻假负载和参考温度探头。按 BOM 实物核对型号。11月18日复核时，导热膏已标绿，第12行 Pololu 1451 仍未标绿。Yuchen 先问 staff 能否借到这块板或经 TA 核对的替代板，然后立刻开始搭保护线束。Qianya 确认主程序工程及依赖能编译，Yiran 拿板开始接线。上电前贴好 PLATE、FIN、RUN、VIN_SW 和 GND 标签。

## Yiran Zhu｜控制板接线、显示和结构摆位

- **前 60–90 分钟。** 用评估板 USB 供电。搭两路相同的分压：评估板 5 V → 10 kΩ → 分压点 → MF52 → GND。分压点另经 1 kΩ 接 ADC，ADC 脚到 GND 并 1 µF。托盘走 PC0（J203-1），散热器底部走 PC1（J203-2）。记下每个 10 kΩ 电阻实测值和探头标签。室温接近 25°C 时 ADC 端约半个供电电压，手捏探头时电压应下降。这是接线检查。
- **同时把界面一次接齐。** MODE→PD2（J201-3），SET→PD3（J201-4），按钮另一边接 GND，由固件开启内部上拉。TFT 为 D/C→PC3、CS→PB2、MOSI→PB3、SCK→PB5、RST→J204 第5脚、LITE→5 V。J202 第3脚是 RESET_SENSE。OLED 为 SDA→PC4、SCL→PC5，先按模块实物版本确认供电与 I²C 跳线。旧 Lab 4 的 PB0、PB1 和 PD6 屏幕接法已停用。[开发板实际复位脚](https://onlinedocs.microchip.com/oxy/GUID-FC2A0384-AC9D-45B4-951E-5C0DEFE8B2E9-en-US-5/GUID-774BA507-E6FE-4905-968C-100B14548E6A.html) · [OLED 版本接线](https://learn.adafruit.com/monochrome-oled-breakouts/wiring-128x64-oleds)
- **交给 Qianya。** 提供一张带标签的接线照片、两只电阻读数和各探头的室温 ADC 端电压。合台时一起判定双屏冷启动和更新是否正常。之后摆放杯、板、散热器和风扇，安排托盘的独立承重支撑、温控开关接触点和走线空间。结构先用台架摆位，外壳等尺寸和散热有结果再定。
- **复制给 AI。** “我是 T04 的 Yiran。请按本计划和共享 BOM F 列核对我上传的接线图、实际 OLED 版本和两路 ADC 电压。按最可能的原因给我最多三个排查动作，每步写正常现象。保留已有接线，先标出必须确认的未知引脚。请讲原理并审查证据，固件由我们自己写。”

## Yuchen He｜12 V 线束、保护与第一次加热

- **前 60–90 分钟。** 用限流台式电源。把保险丝后的 12 V 分成独立支路：RXEF050→风扇、RXEF075→4739 的 VIN、继电器常开触点→VIN_SW。两只 1000 µF 电容按极性并接在保险丝后、继电器前。12 V 负端与逻辑 GND 共用参考。开发板暂时保留 USB 供电，buck 的 5 V 单独测量，切换外供前按 J300/R300 指南确认隔离。[开发板供电指南](https://onlinedocs.microchip.com/oxy/GUID-FC2A0384-AC9D-45B4-951E-5C0DEFE8B2E9-en-US-5/GUID-E04400C3-390E-47B1-908E-E905BFF398AA.html)
- **保护链只搭一遍。** 保险丝后的 12 V → 两只常闭 67L060 串联 → 继电器线圈 → IRLB8721 漏极，源极接 GND。PB0 经 1 kΩ 到栅极，栅源间接 47 kΩ。续流二极管跨线圈，带环端在线圈正端。用型号图和万用表区分线圈与常开触点。VIN_SW 经 100 kΩ 到 PC2，再用 33 kΩ 从 PC2 到地，12 V 时该节点约 2.98 V。先用表确认分压，再接 ADC。大电流走额定端子和线材，功率回流直接回电源端子。[继电器资料与底视图](https://components.omron.com/us-en/system/files/2025-01/datasheet_pdf/J117-E1.pdf)
- **交给 Qianya。** 提供 buck 空载／接对应负载时的电压和 VIN_SW 的 OFF/RUN 读数。H 桥缺件时，借 120 Ω／5 W 或等效额定电阻接 VIN_SW 与 GND，验证保护链；H 桥到手后把同一电阻移至 OUTA/OUTB。Yuchen 负责 12 V 上电，Qianya 负责命令，Yiran 记录。第一次装真 TEC 前固定散热器、风扇、两颗 NTC 和温控开关，托盘独立承重。干台架、低功率、先热后冷。
- **复制给 AI。** “我是 T04 的 Yuchen。以下是实际元件标记、接线照、台式电源设定和 DMM/示波器读数。请按本计划逐段核对保险丝后的支路、线圈二极管方向、VIN_SW 和 PC2 的预期电压，指出哪一个下一步测量最能定位问题。依据实际测量判断，固件由学生自己写。”

## Qianya Gao｜主程序、联调与报告证据

- **前 90–120 分钟。** 复用 `testLCD.c` 的绘图逻辑和 `button_test.c` 的按键验证思路，用一份课程允许的学生工程接管 ADC、MODE/SET 和显示。按现有库分开 Port B 与 PC3 的操作，移除旧 TFT 的 PB0 D/C、PB1 复位、PD6 背光和 PD7 计时输出。TFT 初始化保留软件复位。保留 Timer1/PB1 给 TEC PWM，另选时间基准供去抖和时间戳。先连控制板，在 12 V 级断开时做到两路读数、模式和画面同步。
- **功率接口。** PB0 只控制继电器 RUN，PB1/OC1A→PWM、PD4→INA、PD5→INB。PD6/PD7 分别读取 ENA/DIAGA、ENB/DIAGB，均为 MCU 输入，载板 VDD 接已确认的逻辑 5 V。PWM、INA、INB 使用设计中的下拉。启动、复位和无效传感器时保持 OFF。RUN 后等 VIN_SW 建立再允许 PWM，运行时遇到失电或故障则停驱动并锁存 FAULT。恢复后按项目要求手动回到 OFF。换向遵循原有停驱动条件、至少 1 s 和两处 18–40°C 的门槛。[Pololu 1451 引脚与规格](https://www.pololu.com/product/1451)
- **交给全组。** 交一份可复现的学生工程版本和原始日志。记录 MODE 释放、SET 确认按下及状态显示完成的时点，在双屏工作时测。记下编译版本和定时器来源；把证据和实际结果汇入 Sprint 2 README 小节，三人一起复核。涉及 UART 语音的代码和接线排到核心闭环之后，先确认获准的辅助固件与实物模块。
- **复制给 AI。** “我是 T04 的 Qianya。请审阅我已经写的学生代码和这张引脚表，指出可能被旧库重复占用的 GPIO、定时器和中断，或日志中无法支持的结论。用文件位置、原因和一项验证动作反馈，不生成 C 代码、伪代码、补丁或最终实现。”

## 合台只跑一套验收

- **控制板先上电。** 保持 12 V 输出级断开，确认双屏冷启动、复位为 OFF、两颗 NTC 对应通道响应。按 MODE/SET，记录 SRS-05 响应目标 200 ms 和 SRS-04 状态刷新目标 250 ms。一个 USB 程序版本贯穿整个过程。
- **加电阻负载。** Yuchen 用限流电源给保护线束供电，Qianya 令其运行。测 VIN_SW，分别打开两条温控开关路径，检查实际负载断电及 FAULT 保持，恢复回路后确认不会自行再启动。室温模拟覆盖 HRS-05 的电气分项。真实开关动作温度用参考探头和受控干式热源测，安装后的滞后和停机后温峰另记。保持 TEC 的 55°C 软件保护。
- **H 桥到手后增加一次负载测量。** 用原线束和原假负载，验证 0% 输出、10 kHz PWM、两种极性、换向先停以及两路保护切断。差分测量用 TA 核对的探头接法。通过再把电阻换成装好的 TEC。实际运行从零占空比缓升、先干台架短时加热。测过导通脉冲电流和实际轨电压后再提高功率。50% 是计划上限，工程门槛为 TEC 导通电流不超过 6 A 或实物规格的更严限制。之后依次做保温、受控降温和带水匹配基线。语音最后并入，复查同开时电源。
- **一次采齐证据。** 保存当天一张带标签的接线照片、一份原始串口／仪表记录，加上源码 commit、供电条件及测试人员。每项写实际测到了什么、门槛和结论。记录可复用到下一轮，硬件变更后只重测受影响的项。

## Sprint 2 和 MVP 的交接

按手册准备 11月20日 23:59 的 Sprint 2 README PDF，提前约 Anjali 的 15–20 分钟 review。手册每轮要求至少验证一条 HRS 和一条 SRS。优先收齐 SRS-04/05 和 HRS-05 的真实证据。若 H 桥缺件导致 HRS-05 只有分项，向 AM 展示已做的测量并确认替代覆盖，避免把部分结果写成完整通过。公开课程日程列 MVP 为 11月25日，手册仍写 11月20日，Yuchen 在本次 review 前确认 T04 的实际时段。

每人交接只留一行：**完成项｜当前接线或代码版本｜实测值／证据链接｜真正卡点｜下一位接手人**。团队用共享文档讨论，确定的接线变更同步更新共享 BOM 与 GitHub 版本。课程规定最终项目固件由学生本人编写并理解。问 AI 时附自己的接线、仪表读数和已写代码片段，优先请求原理、审查与验证建议。
