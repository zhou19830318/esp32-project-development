# ESP32 Project Development Skill

面向 AI 编程助手的生产级 ESP32 嵌入式开发技能。它把“先澄清硬件事实、再实现最小路径、最后通过真实验证”的工作方式固化到一个可复用的 `SKILL.md` 中，帮助 AI 更可靠地启动、开发、调试、测试和交付 ESP32 项目。

本项目适用于 ESP32、ESP32-S2/S3、ESP32-C2/C3/C5/C6、ESP32-H2/P4 等系列，但不会把不同 SoC 当成同一种硬件。所有芯片、封装、Flash/PSRAM、GPIO、安全特性和框架版本相关的结论，都要求根据具体目标重新核对。

## 核心理念

这个 Skill 受到 [Karpathy-inspired coding guidelines](https://github.com/multica-ai/andrej-karpathy-skills) 的启发，将四个通用原则应用到 ESP32 开发：

1. **编码前思考**：先确认 SoC、revision、开发板、供电、引脚、外设、框架版本和验收标准，不在缺少硬件事实时猜测。
2. **简洁优先**：先完成一条最短可验证路径，避免为一次性需求引入过度抽象、隐式重试和无必要的框架。
3. **精准修改**：只修改与需求直接相关的文件和配置，不顺手升级依赖、重构无关代码或改变未授权的硬件映射。
4. **目标驱动执行**：把“让它工作”改写成可以编译、烧录、观察、测量和复现的成功标准。

## 覆盖范围

### 技术栈与工程化

- ESP-IDF stable、CMake、Ninja、`idf.py` 和 Component Manager
- `idf_component.yml`、`dependencies.lock`、组件依赖边界和版本锁定
- Arduino Core、Arduino-as-component、PlatformIO 和 ESP-IDF BSP 的选型边界
- 多 target 构建、`sdkconfig`、分区表、工具链和可复现构建

### 硬件与外设

- 芯片 revision、封装/模组、Flash/PSRAM、Quad/Octal 和电源设计
- GPIO 复用、启动绑带、BOOT/RESET、EN/CHIP_PU、USB/JTAG/UART
- I2C、SPI、UART、ADC、DMA、中断和总线故障恢复
- 电平转换、上拉、时序、信号完整性和实际电流/功耗测量

### 实时系统与资源

- FreeRTOS 任务、队列、任务通知、互斥锁和双核并发
- ISR-safe API、IRAM-safe ISR、Flash cache disabled 场景
- IWDT、TWDT、任务栈、heap capability、DMA buffer 和 PSRAM 边界
- 堆碎片、内存水位、栈高水位、panic 和 core dump 诊断

### 网络与设备安全

- ESP-NETIF 初始化和 Wi-Fi/IP 状态机
- DNS、SNTP、TLS、CA、SNI、证书轮换和时间可信状态
- WPA2/WPA3、PMF、OWE、Bluetooth LE 安全和 bonding
- NVS Encryption、Flash Encryption、Secure Boot、下载口和凭据保护

### 存储与升级

- NVS 配置、schema migration、掉电恢复和写放大控制
- SPIFFS、FAT、wear levelling 和文件系统容量门限
- 双 OTA slot、`otadata`、应用回滚和 anti-rollback
- 分区表、镜像 digest、签名验证和升级失败恢复

### 测试、发布与量产

- host 单元测试、Unity、pytest-embedded 和真实硬件测试
- clean build、芯片/版本矩阵、长稳、故障注入和资源压力测试
- panic、watchdog、brownout、堆破坏、串口和网络故障分析
- 量产烧录、芯片身份、Flash/PSRAM、安全 eFuse、镜像 digest 和工站追溯

## 适合什么时候使用

在以下任务中启用这个 Skill：

- 从零创建 ESP32 项目或为新开发板建立固件工程
- 根据传感器、显示屏、继电器、电机或通信模块实现功能
- 修改已有 ESP-IDF、Arduino 或 PlatformIO 项目
- 调试编译失败、链接错误、烧录失败、串口乱码、panic、看门狗和异常重启
- 实现 Wi-Fi、Bluetooth、TLS、NVS、OTA、低功耗或设备安全
- 在多个 ESP32 SoC、开发板或产品 SKU 之间迁移固件
- 为固件增加 CI、硬件测试、量产烧录和升级回滚流程
- 对现有 ESP32 代码进行生产级风险审查

不建议仅凭这个 Skill 代替芯片数据手册、原理图、Errata、官方硬件设计指南或专业的电源/射频/安全审核。它的作用是约束 AI 的开发流程和判断方式，而不是隐藏硬件不确定性。

## AI 的标准工作流

### 1. 收集项目事实

AI 应先记录：

- 精确 SoC、revision、封装/模组和开发板/PCB 版本
- Flash/PSRAM 容量、电压、Quad/Octal 和供电/复位设计
- ESP-IDF、Arduino 或 PlatformIO 的精确版本/commit
- GPIO、总线、外设、电平、启动绑带和板级冲突
- 网络、凭据、安全启动、Flash/NVS 加密和 OTA 要求
- 可测量的成功标准、故障行为和真实硬件验证条件

缺少关键事实时，AI 应标记 `UNKNOWN`，提出澄清问题，而不是默默选择一个开发板或 GPIO 映射。

### 2. 建立最小路径

新板或新环境应先完成：

```bash
idf.py --version
idf.py --list-targets
idf.py set-target <target>
idf.py reconfigure
idf.py build
idf.py -p <PORT> flash
idf.py -p <PORT> monitor
```

> 上面的 `set-target` 只在目标变化或新项目初始化时执行。若使用 Arduino 或 PlatformIO，应替换为项目实际的构建命令。

验证能否构建、烧录、启动并观察日志，再接入完整业务。每次排障只改变一个变量，避免同时修改代码、接线、波特率和分区配置。

### 3. 实现并验证

对每项需求定义正常路径、超时、失败码、恢复动作和资源预算。重点检查：

- ISR 是否只调用 ISR-safe API，是否错误访问 Flash/PSRAM
- 任务、队列、通知、互斥锁和 buffer 的所有权是否明确
- GPIO、电源、逻辑电平、总线地址和外设时序是否符合硬件
- 网络业务是否只在 `GOT_IP` 和可信时间后启动
- TLS 是否验证 CA、主机名、SNI 和证书有效期
- NVS、分区表、OTA slot、rollback 和 anti-rollback 是否一致
- 堆/栈水位、看门狗、功耗、日志吞吐和故障证据是否可测量

### 4. 交付并追溯

交付结果时必须区分：

- 已编译
- 已烧录
- 已通过串口启动验证
- 已在真实硬件验证
- 已通过异常、升级、安全和量产门禁

无法接触真实设备时，AI 必须明确说明硬件验证尚未完成，并给出用户可以执行的命令、接线前提和预期日志。

## 生产级质量门禁

| 阶段 | 最低要求 |
| --- | --- |
| 开发 | clean build、静态检查、编译警告检查、host/Unity 测试、组件依赖和许可证审查 |
| 硬件 | 实际刷写、芯片识别、BOOT/RESET、冷/热/慢上电、关键外设、网络和低功耗测试 |
| 发布 | SoC/revision 矩阵、长稳、内存水位、watchdog、panic/core dump、掉电 OTA、回滚和签名测试 |
| 量产 | 芯片 ID、revision、MAC/序列号、Flash/PSRAM、镜像 digest、分区表、安全 eFuse、启动和功能验收 |

生产构建应保存 bootloader、partition table、app、ELF、map、`flash_args`、`sdkconfig`、工具版本、镜像 SHA-256、原始日志和测试报告。烧录偏移必须来自当前构建生成物，不应手抄地址。

## 安装与使用

本仓库是一个单文件 Skill，核心文件为 [`SKILL.md`](./SKILL.md)。将它复制到 AI 编程工具支持的 skills 目录，或将其内容合并到项目级的开发规则文件中。

仓库还提供了一个不依赖特定开发板 GPIO 的 [ESP-IDF 快速开始示例](./examples/quickstart/)。它只输出芯片信息、内存水位、复位原因和每秒 heartbeat，用于先验证工具链、编译、烧录和串口监视链路，再开始接入实际外设。

对于 Manus，直接使用仓库中的 [`SKILL.md`](https://github.com/zhou19830318/esp32-project-development/blob/main/SKILL.md) 即可。Skill 的元数据会在任务匹配时触发，正文会在进入 ESP32 开发任务后加载。

它可以和项目自己的规则组合使用，例如：

```text
项目规则：
- 目标芯片：ESP32-S3-WROOM-1-N16R8
- 框架：ESP-IDF v5.4.x
- 传感器：I2C，GPIO8/GPIO9，地址 0x76
- 所有网络凭据来自受保护的 NVS，不得写入仓库
- 发布前必须通过 OTA 回滚测试
```

项目自己的硬件事实和验收标准优先于 Skill 中的示例。Skill 只提供通用流程和风险边界。

### 快速开始示例

```bash
cd examples/quickstart
idf.py set-target <target>
idf.py build
idf.py -p <PORT> flash monitor
```

完整说明、预期日志和串口排障步骤见 [`examples/quickstart/README.md`](./examples/quickstart/README.md)。

## 权威参考

- [ESP-IDF stable documentation](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/)
- [ESP-IDF versions and compatibility](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/versions.html)
- [ESP-IDF build system](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/build-system.html)
- [ESP-IDF Component Manager](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-guides/tools/idf-component-manager.html)
- [ESP-IDF hardware and GPIO reference](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/gpio.html)
- [ESP-IDF FreeRTOS integration](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/freertos.html)
- [ESP-IDF OTA](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/ota.html)
- [ESP-IDF security guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/security/security.html)
- [ESP-IDF testing with pytest](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/contribute/esp-idf-tests-with-pytest.html)
- [PlatformIO Espressif32 platform](https://docs.platformio.org/en/latest/platforms/espressif32.html)
- [Arduino-ESP32 as an ESP-IDF component](https://docs.espressif.com/projects/arduino-esp32/en/latest/esp-idf_component.html)

## 贡献

欢迎通过 Issue 或 Pull Request 改进这个 Skill。建议贡献内容满足以下条件：

1. 优先引用 Espressif、FreeRTOS、Arduino-ESP32 或 PlatformIO 的权威资料。
2. 明确标注结论适用的 SoC、芯片 revision、ESP-IDF/Arduino/PlatformIO 版本。
3. 将“通用规则”和“特定芯片规则”分开，避免把单板经验泛化。
4. 提供可执行的验证命令、测试条件或故障复现步骤。
5. 保持规则简洁，避免把 `SKILL.md` 变成 API 手册。
6. 不提交真实密码、令牌、私钥、量产凭据、设备序列号或未公开的硬件资料。

## 文件结构

```text
esp32-project-development/
├── SKILL.md       # AI 实际加载的技能规则
├── README.md      # 面向 GitHub 用户的项目说明
└── examples/
    └── quickstart/ # 不依赖特定 GPIO 的 ESP-IDF 冒烟测试项目
```

## 许可证

当前仓库未声明独立开源许可证。如需在团队或产品中分发、修改或集成，请先补充明确的 LICENSE 文件和版权归属。
