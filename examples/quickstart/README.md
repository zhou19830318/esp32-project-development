# ESP32 Quickstart

这是一个不依赖特定开发板 GPIO 的最小 ESP-IDF 示例，用于验证 ESP32 开发环境和开发板的基本链路：

1. ESP-IDF 工具链可以正常使用。
2. 项目可以为目标芯片完成配置和编译。
3. 固件可以烧录到设备。
4. 串口监视器可以看到启动信息和周期性心跳。
5. 设备能够持续运行，并报告堆内存和复位原因。

示例不控制 LED、不读取传感器，也不依赖特定 USB-UART 芯片，因此适合先验证新板、新电脑或新工具链。它不能替代目标产品的 GPIO、外设、电源、联网或低功耗测试。

## 前置条件

- 已安装与项目匹配的 ESP-IDF stable 版本。
- ESP32 开发板通过 USB 数据线连接到电脑。
- 已确认芯片 target 和串口端口。
- USB 数据线支持数据传输，并且串口没有被其他程序占用。

在 ESP-IDF 环境终端中执行后续命令。若使用 VS Code ESP-IDF Extension，请在其配置的 ESP-IDF 终端中运行。

## 构建、烧录和监视

从本目录执行：

```bash
cd examples/quickstart
idf.py --list-targets
idf.py set-target <target>
idf.py build
idf.py -p <PORT> flash monitor
```

将 `<target>` 替换为实际芯片目标，例如：

```bash
idf.py set-target esp32       # 经典 ESP32
idf.py set-target esp32s3     # ESP32-S3
idf.py set-target esp32c3     # ESP32-C3
idf.py set-target esp32c6     # ESP32-C6
```

将 `<PORT>` 替换为开发板串口：

- Linux：常见为 `/dev/ttyUSB0` 或 `/dev/ttyACM0`
- macOS：常见为 `/dev/cu.usbserial-*` 或 `/dev/cu.usbmodem-*`
- Windows：常见为 `COM3`、`COM4` 等

首次使用或切换 target 后，`set-target` 会重新生成目标配置。不要把一个芯片的 `build` 目录直接用于另一个芯片。

如果自动下载失败，按住 BOOT，再按一下 RESET，释放 BOOT 后重新执行 flash。若 Linux 报串口权限错误，确认当前用户已加入 `dialout` 或发行版对应的串口用户组，并重新登录。

## 预期输出

串口监视器通常使用 115200 波特率。启动后应看到类似日志：

```text
I (xxx) quickstart: ESP-IDF version: v5.x.x
I (xxx) quickstart: chip model=... revision=... cores=... features=...
I (xxx) quickstart: free heap=... bytes, minimum free heap=... bytes
I (xxx) quickstart: reset reason=...
I (xxx) quickstart: ESP32 quickstart is running
I (xxx) quickstart: heartbeat=0, free heap=... bytes, minimum free heap=... bytes
I (xxx) quickstart: heartbeat=1, free heap=... bytes, minimum free heap=... bytes
```

退出 monitor：`Ctrl+]`。

## 如何判断验证通过

- `idf.py build` 成功且生成 bootloader、partition table、应用镜像和 ELF。
- `flash` 能识别目标芯片并完成写入校验。
- monitor 能看到 ESP-IDF 版本、芯片信息、复位原因和 heartbeat。
- heartbeat 每秒递增，设备没有持续重启、panic 或 watchdog reset。
- minimum free heap 在持续运行期间没有异常下降。

这个示例只验证基础工具链和启动链路。生产项目仍需根据实际板卡继续验证 GPIO、供电、外设、网络、安全、OTA、异常恢复、温度、电流和低功耗。

## 常见问题

### 没有串口输出

先确认使用的是数据线、正确端口和正确波特率；关闭其他串口终端后重新 reset。确认应用没有被配置为关闭日志输出。

### 烧录时无法连接芯片

确认 `set-target` 与芯片一致，检查 USB-UART 驱动和串口权限；手动进入下载模式后再烧录。不要先执行 `erase-flash`，除非明确需要删除设备数据。

### 输出乱码

检查 monitor 波特率、晶振设置、端口和复位状态。不要把乱码直接归因于应用代码。

### 编译找不到 ESP-IDF

确认当前终端已加载 ESP-IDF 环境，并检查：

```bash
idf.py --version
echo "$IDF_PATH"
```

## 下一步

基础链路通过后，再复制本示例作为项目起点，并按实际硬件补充：

- 项目硬件事实表和 pin budget
- 传感器/显示屏/执行器驱动
- 明确的任务、队列、超时和错误恢复
- NVS 配置和 schema migration
- Wi-Fi/TLS/Bluetooth 安全策略
- 分区表、OTA slot、rollback 和升级测试
- Unity/pytest-embedded、CI 和量产测试
