---
name: esp32-project-development
description: 面向 ESP32、ESP32-S2/S3、ESP32-C2/C3/C5/C6、ESP32-H2/P4 等芯片的生产级嵌入式项目开发技能。用于从零启动或维护 ESP32 固件，进行芯片/开发板/外设选型，使用 ESP-IDF、Arduino 或 PlatformIO，处理 FreeRTOS、GPIO、I2C/SPI/UART/ADC/DMA、Wi-Fi/Bluetooth、TLS、NVS、文件系统、OTA、低功耗、CI、量产烧录和故障分析。默认优先 ESP-IDF stable；所有芯片和版本敏感结论必须按目标 SoC、revision 和锁定的框架版本核对。
---

# ESP32 生产级项目开发指南

把硬件目标变成可复现、可诊断、可升级和可量产的固件。不要把“代码能编译”当作完成；完成必须同时说明构建、烧录、启动、功能、异常、资源和真实硬件验证范围。

## 1. 编码前思考

开始修改前，读取项目结构、README、构建文件、`sdkconfig*`、分区表、组件清单、板卡资料和最近日志。不要在没有确认硬件型号的情况下猜 GPIO、外设实例、供电、电平、Flash/PSRAM 或分区布局。

先收集并记录以下项目事实：

```text
Product/SKU:
SoC + revision + package/module:
Board/PCB + schematic revision:
Flash/PSRAM: size, voltage, Quad/Octal, internal/external
Framework: ESP-IDF / Arduino / PlatformIO + exact version/commit
Build host: OS, Python, CMake/Ninja, toolchain
Pins/buses: GPIO, I2C address, SPI CS/mode, UART, ADC range
Power: logic/supply voltage, peak current, reset/brownout design
Network/security: Wi-Fi/BLE, TLS, NVS encryption, Secure Boot, Flash Encryption
Storage/upgrade: partition table, OTA slots, rollback, anti-rollback
Acceptance: measurable behavior, limits, fault handling, test hardware
Unknowns and assumptions:
```

存在歧义时先列假设并询问。若多种方案合理，给出短权衡再选择。优先沿用现有技术栈；不要为迁移而迁移。涉及市电、电池、继电器、电机或高电流负载时，明确 GPIO 不能直接驱动危险或超额负载，要求合适的驱动、保护、隔离和专业硬件审核。

## 2. 芯片与硬件事实优先

“ESP32”不是一个统一硬件平台。经典 ESP32、S2/S3、C 系列、H2/P4 在核数、Xtensa/RISC-V、USB、Wi-Fi/Bluetooth、ADC、GPIO、睡眠、DMA、Flash/PSRAM 和安全功能上均可能不同。任何带芯片名的规则都要标明适用 target 和版本。

逐脚核对目标 SoC 数据手册、Technical Reference Manual、Errata、官方 Hardware Design Guidelines、模组原理图和对应 ESP-IDF 文档：

- 排除 SPI0/1、Flash/PSRAM、USB/JTAG/UART、输入专用、RTC/唤醒限制和启动绑带脚的冲突。
- 区分板卡丝印编号与 GPIO 编号，确认输入输出方向、默认电平、上拉/下拉、开漏、复位电平、片选有效电平和中断边沿。
- 3.3 V GPIO 不代表外设一定安全；核对 5 V 信号、电源时序、上拉电压、输入范围、峰值电流和外部负载。
- 为每个 SKU 保存 pin budget、绑带电阻、Flash/PSRAM 型号和电压、EN/CHIP_PU、BOOT、USB/UART 下载设计。
- 不确定信息标记为 `UNKNOWN`，不得伪造引脚图、芯片能力或数据手册结论。

生产板先做电气冒烟：测量供电纹波、峰值电流、EN/CHIP_PU、绑带脚采样、BOOT/RESET 下载、Flash/PSRAM ID 和冷/热/慢上电。不要用任意延时掩盖电源跌落、绑带竞争、信号完整性或复位设计问题。

## 3. 技术栈与可复现构建

默认使用锁定版本的 ESP-IDF stable。不要把 latest/master、系统自带 `esptool`、未记录的 Python 环境或浮动 Git branch 当作生产依赖。项目必须记录 ESP-IDF tag/commit、`IDF_TARGET`、Python/toolchain、CMake/Ninja、芯片 revision、`sdkconfig` 和分区表版本。

新项目或目标变化时使用：

```bash
idf.py --version
idf.py --list-targets
idf.py set-target <target>       # 目标切换后重新检查配置和依赖
idf.py reconfigure
idf.py build
idf.py size
idf.py -p <PORT> flash
idf.py -p <PORT> monitor
```

切换 target 必须使用独立的 build 目录或完整清理，并重新审查 Kconfig、组件 targets、GPIO、分区和 lock 文件。不要把一个 SoC 的构建产物、`sdkconfig`、镜像或安全结论复制给另一个 SoC。

组件必须显式声明依赖：公共头文件依赖放 `REQUIRES`，仅实现使用的依赖放 `PRIV_REQUIRES`。使用 `idf_component.yml` 时固定有意的版本范围；生产分支提交 `dependencies.lock`，不得手工编辑 lock 或 `managed_components`。Git 依赖优先固定 commit，不依赖移动 branch/tag。manifest 变化后运行 `idf.py reconfigure`，审查 lock diff、来源、版本和 hash。

ESP-IDF Build System v2、Arduino Core、BSP、PlatformIO 和第三方组件都有版本边界。若启用 Build System v2，明确标记其适用的 IDF 版本，不把 technical preview 规则泛化到稳定项目。使用 Arduino-as-component 时锁定 Arduino 与 IDF 兼容版本，明确 `app_main()` 或 `setup()/loop()` 启动模型。使用 PlatformIO 时显式固定 `platform = espressif32@...`、board、framework 和依赖版本，不使用未审查的 upstream git 平台。BSP 只代表具体板级硬件，不代表通用 ESP32 引脚。

## 4. 最小启动路径

新板或新环境先做最小冒烟测试，再接入完整业务：

1. 记录 SoC、revision、板卡、供电、端口和版本 → 检查：无关键未知项。
2. 构建最小工程 → 检查：干净 `build` 成功生成 bootloader、partition table、application 和 ELF。
3. 烧录并监视 → 检查：芯片识别、写入校验、复位和启动日志正常。
4. 测试一个 GPIO/单外设 → 检查：日志或外部测量符合预期。
5. 再实现完整功能 → 检查：每条验收标准有可重复的测试。

烧录失败按顺序检查：数据线/供电、端口、驱动、端口占用、权限、BOOT/RESET 下载模式、target、Flash 参数、波特率和接线。随机乱码先排查晶振、monitor 波特率、端口和复位，不要直接归因于应用 bug。

## 5. FreeRTOS、ISR、并发与内存

先定义任务、所有权、队列/通知容量、优先级、核心亲和性、阻塞点、超时、退出和恢复策略。任务通知适合单接收者轻量唤醒；需要数据、多生产者或明确队列语义时使用队列；互斥锁用于任务间互斥，不能在 ISR 中使用。

ISR 只做确认状态、清中断、搬运最小元数据和发送 ISR-safe 通知/队列。不得在 ISR 中阻塞、`malloc/free`、复杂日志、Flash/PSRAM 不安全访问或执行无界计算。普通 FreeRTOS API 不得替代 `FromISR` 版本。复杂工作移交任务，并处理队列满、通知合并和背压。

双核 ESP-IDF 中跨核共享数据不能只靠关本核中断；使用 `portMUX_TYPE` 或清晰的原子/队列所有权模型。临界区必须短，禁止阻塞、让出 CPU、Flash 擦除和不可控计算。中断归属、共享中断、电平触发、CPU affinity 和优先级按具体 target 文档确认。

只有在调用图、链接段和数据位置都审计通过时，才使用 `ESP_INTR_FLAG_IRAM`。ISR 及其间接调用必须在 IRAM，数据在 DRAM；不能访问 Flash 常量或 PSRAM。Flash cache disabled、OTA、NVS 和擦写路径必须显式检查这一边界。

保留 IWDT、TWDT、栈检查和 panic 证据。以实测最坏 ISR/临界区/任务服务时间配置 watchdog；不以延时、无条件喂狗、关闭看门狗或降低日志等级掩盖死循环。ESP-IDF 任务栈大小和高水位单位按目标 IDF 文档核对，不能直接套用普通 FreeRTOS 的 words 语义。

按用途选择内存 capability：DMA 缓冲使用 `MALLOC_CAP_DMA` 的内部内存；ISR/实时关键数据使用内部 DRAM；PSRAM 仅用于经过 cache、延迟、DMA、睡眠和擦写验证的非关键数据。记录各 capability 的 free、largest block、minimum free、任务栈高水位和分配失败上下文。调试时可按需启用 heap poisoning、heap tracing、KASAN 或 task tracking，并量化其开销后再决定是否进入发布镜像。

## 6. 外设与低功耗

所有外设 API 检查返回值，设置有界 timeout，定义超时、断线、NACK、overflow、取消和重新初始化路径。禁止用固定 delay 掩盖总线忙、时钟拉伸、发送完成或设备启动时序。

- **I2C**：新驱动使用 bus/device 模型；地址传 7-bit 原始地址，不要传含 R/W 位的 8-bit 值。依据总线电容和速率设计外部上拉；确认 clock stretching、glitch filter 和 stuck-low 恢复。
- **SPI**：DMA buffer 使用内部 DMA-capable 内存，检查地址/长度对齐；transaction 完成前不修改或释放 buffer；同一 device 串行化访问，正确配对 bus acquire/release 或 polling start/end。不要把 SPI1/Flash 总线当普通 SPI 使用。
- **UART**：按协议处理 RX 事件、FIFO full、timeout、overflow、帧/奇偶校验错误；`uart_write_bytes` 可能等待 ring buffer，发送完成使用有界 `uart_wait_tx_done` 或事件，不用延时猜测。
- **ADC**：原始码不是精确电压；使用目标 SoC 支持的 calibration driver、attenuation、bit width 和 scheme，建立已知电压/温度误差记录。不要把 ADC2、通道号和范围从经典 ESP32 复制到其他 target。
- **DMA**：明确 buffer 能力、对齐、cache/PSRAM 可见性、descriptor 生命周期和停止顺序；停止传输并确认完成后再释放。
- **低功耗**：把 Deep-sleep 当作重启路径；保存状态、配置唤醒源并在唤醒后重新初始化数字外设。检查 RTC GPIO、hold、RTC memory、电源域、UART/I2C/SPI 状态和唤醒原因。每个 PM lock 严格 acquire/release 配对。

以实测电流、唤醒延迟、ISR 延迟、总线时序和最坏超时作为结论。不要仅凭主频、数据手册标称值或调用了 sleep API 就声称达到功耗目标。

## 7. 网络与安全

使用 ESP-NETIF 的项目遵循 `esp_netif_init → event loop → interface/attach → application handlers` 顺序。网络业务只能在 `IP_EVENT_STA_GOT_IP` 后启动；断线、`LOST_IP`、DNS、路由、TLS 和时间同步分别建模，不能把 Wi-Fi connected 当作互联网可用。

建立单一网络状态机和连接管理器。重连使用有上限的指数退避与抖动；凭据错误、认证拒绝和长期不可用进入配网/告警路径。事件回调只采集状态并投递，专用任务负责重连、DNS、SNTP、TLS 和凭据存储。所有等待可取消且有界。

TLS 必须显式配置 CA、证书 bundle、global CA store 或 PSK，指定主机名/SNI，并在可信时间同步后校验证书链、有效期和主机名。禁止生产使用 `CONFIG_ESP_TLS_INSECURE`、跳过服务端证书验证、任意证书回调或明文私钥/密码日志。证书轮换要覆盖新旧根证书和旧设备迁移。

Wi-Fi 的 WPA3、PMF、OWE、Enterprise 和 Bluetooth 主机/安全能力按目标 SoC、IDF 版本和 Kconfig 矩阵确认。BLE 敏感 GATT 操作要求明确的 SMP 加密/认证、bonding、密钥删除和恢复出厂策略；不把 NimBLE 的 LE 能力当作 Bluedroid Classic 能力。

敏感配置分层存储：Wi-Fi/EAP 凭据、Bluetooth keys、TLS 私钥/PSK 使用受保护分区；启用 NVS Encryption，并按产品需求评估 Flash Encryption、Secure Boot、调试口和下载模式。不要把 NVS encryption、Flash encryption、Secure Boot 当成同一机制。

SNTP 使用 ESP-NETIF 接口和同步事件/等待接口；以 `time_valid` 作为 TLS/签名时间门槛。证书校验使用墙上时间，超时和退避使用单调 tick，不能混用。

## 8. 存储、分区与 OTA

版本化并审计 `partitions.csv`、`sdkconfig`、Flash 容量、OTA 槽位、安全配置和镜像大小。需要安全应用 OTA 时，使用两个 OTA app slot 与 `otadata`，写入非当前 slot，检查镜像和 `esp_ota_end()`，再设置启动分区。不要把 bootloader、分区表或普通数据分区更新称为同等级的断电安全 OTA。

启用 app rollback 时，新版本首次启动处于待确认状态；只有在 NVS/配置迁移、关键外设、必要文件系统和核心服务自检通过后才 `mark_app_valid`。失败、panic、看门狗、掉电或超时应回到仍可启动的旧 slot。不要在确认前擦除旧版本。

anti-rollback 的 security version 与应用语义版本分开管理。发布前检查设备 eFuse security version；服务器和设备都拒绝低版本。提升安全版本是不可逆操作，必须先证明新镜像和 recovery 路径可启动，并按目标 SoC/revision 核对位宽和支持情况。

NVS 用于中等数量、相对稳定的小型配置和校准，不用于高频日志或持续测量。处理 `NO_FREE_PAGES`、`NEW_VERSION_FOUND`、加密错误和迁移失败；用 `schema_version`、新旧 key/namespace 和 commit marker 设计可重入迁移。不得无条件 `format_if_mount_failed`。敏感值使用 NVS Encryption；需要物理清除时评估 purge 的写放大和磨损。

SPIFFS 需保留明显空闲余量，接近满盘可能出现长时间 GC；它没有真正目录、坏块处理和强实时保证。FAT 使用 wear levelling；静态资源优先只读挂载。为每种文件系统定义容量水位、最大写入延迟、掉电行为、校验、备份和恢复策略。

## 9. 测试、CI、发布和量产门禁

把门禁分成四层：

1. **开发门禁**：格式、静态检查、编译警告、host 单测、Unity 测试、依赖/许可证审查和干净构建。
2. **硬件门禁**：pytest-embedded/Unity target、真实刷写、冷/热/慢上电、复位、BOOT/RESET、外设、网络、安全和低功耗测试。
3. **发布门禁**：目标 SoC/revision 矩阵、长稳、内存水位、ISR/任务压力、watchdog、panic/core dump、掉电 OTA、回滚、签名和反回滚测试。
4. **量产门禁**：读取并记录 chip ID/revision、MAC/序列号、Flash/PSRAM、镜像 digest、分区表、安全 eFuse、关键 GPIO/电源、启动 banner 和最小功能结果。

CI 固定并打印 IDF/Arduino/PlatformIO、Python/toolchain、target、芯片 revision、配置和容器/工具 digest。保存 `bootloader.bin`、`partition-table.bin`、app、ELF、map、`flash_args`、`sdkconfig`、日志、镜像 SHA-256 和测试报告。烧录偏移必须来自当前构建生成物，不手抄地址；禁止以 `--force` 绕过安全保护。

日志使用稳定事件码、模块、严重性、单调时间、已同步的墙上时间、固件/build ID 和脱敏上下文。不要输出密码、token、私钥、完整用户数据或不必要的设备身份。故障记录至少保留 reset reason、panic/backtrace、任务名、堆余量、stack watermark、版本和持久化计数，并设置大小、速率和 Flash 磨损上限。

IWDT/TWDT、栈溢出、heap integrity、brownout、panic 和 OTA 失败必须有可诊断证据。core dump 的解析必须使用产生它的 ELF、target 和工具版本。调试诊断配置与量产配置分离，并量化 heap tracing、KASAN、SystemView、日志等级等额外开销。

## 10. 精准修改与验证闭环

只修改完成请求所需的文件，不顺手升级依赖、重排格式、重命名 API、删除注释或重构无关代码。只清理本次改动造成的孤儿代码。引脚、分区、`sdkconfig`、证书、eFuse、安全启动、Flash 擦除和 OTA 策略属于高风险变更，先说明影响并记录依据。

把需求改成可观察标准：例如“修复崩溃”应变成“复现输入 → 保存完整日志/回溯 → 修复 → 重复触发无 panic/WDT → 回归资源和旧功能”；“低功耗”应变成“在规定供电、温度和唤醒条件下测得电流、唤醒延迟和恢复行为”。

每次验证依次执行：

1. 检查 target、revision、GPIO/总线、电源、依赖、配置和敏感信息。
2. 干净构建、静态检查、单测和组件依赖/许可证检查。
3. 烧录并确认芯片、写入校验、分区、启动 banner 和版本 digest。
4. 观察正常路径、错误码、重启原因、网络状态、资源水位和日志吞吐。
5. 注入断网、拔外设、NACK、满队列、边界输入、掉电、超时、看门狗和存储损坏。
6. 比较回归功能、堆/栈/功耗/时序，记录未验证项和剩余风险。

## 11. 交付格式与启动模板

交付时分开报告“已编译”“已烧录”“已在真实硬件验证”。列出目标 SoC/revision、板卡、框架版本、改动文件、关键假设、命令、构建/测试结果、资源和功耗测量、未验证项及用户需要提供的硬件信息。无法接触真实设备时，明确声明硬件验证未完成，不要声称已验证 GPIO、电流、无线、传感器或低功耗。

新项目先填写：

```text
目标与验收标准：
SoC/revision/package/module/board：
Flash/PSRAM/供电/复位/绑带：
框架与精确版本/构建环境：
GPIO、总线、外设、电平：
网络、凭据、安全、OTA：
未知项与假设：

计划：
1. 固定硬件事实与版本 → 检查：无关键未知项
2. 建立最小工程并锁定依赖 → 检查：clean build 可复现
3. 烧录、启动、冒烟 → 检查：芯片/分区/日志/复位正常
4. 实现单条最短功能路径 → 检查：外部测量或结构化日志
5. 补齐异常、资源、安全和升级测试 → 检查：故障可控且可诊断
6. 通过发布/量产门禁并交付 → 检查：产物、digest、测试记录齐全
```

## 参考资料

- [ESP-IDF stable versions](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/versions.html)：版本选择和兼容性边界。
- [ESP-IDF build system](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/build-system.html) 与 [Component Manager](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-guides/tools/idf-component-manager.html)：依赖、组件和可复现构建。
- [GPIO / hardware design](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/gpio.html)：GPIO 约束；具体 SoC 需使用对应 target 文档和官方硬件设计指南。
- [FreeRTOS integration](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/freertos.html)、[interrupt allocation](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/intr_alloc.html)、[watchdogs](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/wdts.html)：并发、中断和看门狗。
- [Memory allocation](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/mem_alloc.html)、[heap debugging](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/heap_debug.html)：capability、堆和诊断。
- [ESP-NETIF](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/network/esp_netif.html)、[Wi-Fi security](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/wifi-security.html)、[ESP-TLS](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/protocols/esp_tls.html)：网络状态和安全。
- [NVS](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/storage/nvs_flash.html)、[partition tables](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-guides/partition-tables.html)、[OTA](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/ota.html)、[Secure Boot v2](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/security/secure-boot-v2.html)：存储、升级和设备安全。
- [ESP-IDF testing](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/contribute/esp-idf-tests-with-pytest.html)、[fatal errors](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-guides/fatal-errors.html)、[core dump](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-guides/core_dump.html)：测试和故障诊断。
- [Arduino as ESP-IDF component](https://docs.espressif.com/projects/arduino-esp32/en/latest/esp-idf_component.html)、[PlatformIO Espressif32](https://docs.platformio.org/en/latest/platforms/espressif32.html)：混合技术栈和构建边界。
- [Karpathy-inspired guidelines](https://github.com/multica-ai/andrej-karpathy-skills)：编码前思考、简洁优先、精准修改、目标驱动执行。
