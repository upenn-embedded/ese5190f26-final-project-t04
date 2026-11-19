# ThermoPal Part 1：两路 NTC 独立测试

当前只测试 PLATE 和 FIN 两个温度传感器。程序读取 PC0、PC1 的 ADC 值，记录启动时的基准值，并显示相对基准值的 `delta`。UART 发送函数已经写在 [main.c](main.c) 中，不需要额外的 `uart.c` 或 `uart.h`。

## 接线

| 传感器 | MCU 引脚 | 开发板接口 | 接法 |
| --- | --- | --- | --- |
| PLATE | PC0 / ADC0 | J203-1 | 10 kΩ 上拉到 5 V，NTC 到 GND；分压点经 1 kΩ 到 PC0；1 µF 从 PC0 到 GND |
| FIN | PC1 / ADC1 | J203-2 | 同样结构，但使用独立的分压点、1 kΩ 电阻和 1 µF 电容 |

两路可以共用 5 V 和 GND，但分压点、PC0、PC1 不能连在一起。当前不需要连接 MODE/SET 按钮、屏幕、TEC 或 12 V 电源。接线或改线前先断开 USB；上电前检查 5 V 和 GND 没有短路，固件不能代替这一步。

## 烧录与串口

1. 在 MPLAB X 建立 ATmega328PB、XC8 工程，使用 Xplained Mini 默认 16 MHz 时钟，并将编译优化设为 `-O1` 或更高，以保证 `<util/delay.h>` 延时准确。
2. 将 [main.c](main.c) 加入工程，确保工程中只有一个 `main()`；执行 **Clean and Build**，再执行 **Make and Program Device**。
3. 打开 [SerialTerminal](https://www.serialterminal.com/)，选择 `mEDBG Virtual COM Port`，设置 `9600` baud、`8N1`，启用 **DTR** 后连接。
4. 连接串口后按开发板的 **RESET**，让两只 NTC 保持静止至少 2 秒，以采集新的基准值。若先烧录、后连接串口，重置能让你看到完整的启动信息。

输出示例：

```text
=== PART 1: NTC TEST ===
Baseline: PLATE=627 FIN=620
PLATE=627 base=627 delta=+0 | FIN=620 base=620 delta=+0
PLATE=590 base=627 delta=-37 | FIN=619 base=620 delta=-1
```

`delta` 为当前 ADC 值减去启动基准值；负数表示 ADC 读数下降。示例数值不是你实际应达到的读数。`base` 每行都会重复显示，因此即使错过启动信息也能看清比较基准。`CHECK_LOW` / `CHECK_HIGH` 表示读数接近 0 / 1023，应检查传感器与接线。

## 测试顺序

1. 两只 NTC 分开摆放，静置约 30 秒，观察读数是否稳定，有无突然接近 0 或 1023 的跳变。
2. **只捏 PLATE 的小珠子**约 30 秒，不碰 FIN 或导线：PLATE 的 `delta` 应逐渐变负，FIN 应基本稳定。
3. 松开 PLATE，等待它的读数逐渐恢复。
4. **只捏 FIN 的小珠子**约 30 秒，不碰 PLATE 或导线：FIN 的 `delta` 应逐渐变负，PLATE 应基本稳定。
5. 保存串口输出。如果两路总是一起大幅变化，先断开 USB，再检查两个分压点是否意外相连、PC0/PC1 是否连在一起，以及各自 NTC 的 GND 是否可靠。

这份程序只验证 ADC 读数和两路传感器能否独立响应，不测量真实摄氏温度，也不能判断 5 V 供电是否准确。引脚、默认时钟和虚拟串口/DTR 说明见 [Microchip ATmega328PB Xplained Mini 用户手册](https://ww1.microchip.com/downloads/aemDocuments/documents/MCU08/ProductDocuments/UserGuides/ATmega328PB-Xplained-Mini-UG-DS50002660B.pdf)。
