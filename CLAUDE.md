# CardputerADV

整合 Ultimate-Remote (M5Cardputer 内置 IRDB 浏览器) 与 IRext-AtomS3-Enumerator (红外码学习 + .bin 解码枚举) 的固件, 在 M5Cardputer 上同时拥有两套功能。

**当前版本**: v1.0.0 (2026-07-01)
**项目状态**: 实机验证可启动, UI 排版修复完成, 待用户实际功能测试反馈

## 技术栈

**硬件**:
- M5Cardputer (M5Stack StampS3, ESP32-S3 240MHz, 8MB Flash, 320KB RAM)
- 板载 IR LED: GPIO44
- SD 卡槽: SPI (CS=12, CLK=40, MISO=39, MOSI=14)

**软件**:
- PlatformIO + Arduino 框架
- espressif32 platform 7.0.1, Arduino core 3.x
- M5Cardputer 1.1.1 + M5Unified 0.2.17 + M5GFX
- IRremote 4.7.1 (发射 + 接收)
- IRext C 库 (内部 .bin 解码, 不改动, 在 `src/ir_decode/`)
- ArduinoJson 7.4.3 (配置文件 / 学习码索引)
- ESPAsyncWebServer 3.11.2 + AsyncTCP 3.4.10 (Web 终端)
- base64 1.0.0 (TCP 模式 B 兼容)

**目标 env**: `cardputer-adv` (默认) 或 `m5stack-stamps3` (稳定版)

## 开发指令

```bash
# 编译
pio run -e cardputer-adv

# 烧录固件 (替换 <PORT>, Windows 用 COMx, Linux/Mac 用 /dev/ttyACMx)
pio run -e cardputer-adv -t upload --upload-port <PORT>

# 监视串口
pio device monitor -p <PORT> -b 115200

# 生成 factory.bin (一次性烧到 0x0, 含 bootloader+partitions+app0)
cd .pio/build/cardputer-adv
esptool --chip esp32s3 merge-bin \
  -o CardputerADV-factory.bin \
  --flash-mode dio --flash-size 8MB --flash-freq 80m \
  0x0 bootloader.bin 0x8000 partitions.bin 0x10000 firmware.bin

# 全片擦除 (重要: 改过分区表后必须执行)
esptool --chip esp32s3 --port <PORT> erase_flash
```

## 项目结构

```
CardputerADV/
├── platformio.ini          # 两个 env: cardputer-adv / m5stack-stamps3
├── partitions.csv           # 自定义 8MB 分区表 (nvs + otadata + app0 7.2MB + spiffs 1MB)
├── upload_bins.py           # 模式 B 配套工具 (来自 IRext-AtomS3-Enumerator, 不改动)
├── sd_card_template/        # SD 卡目录结构样例
│   └── IRRemote/            # 所有程序数据集中于此, 禁止散落 SD 卡根
│       ├── configs/config.json
│       ├── irext_bins/      # IRext .bin 文件
│       ├── learned/         # 红外学习 .raw + index.json
│       ├── ir_files/        # Flipper-IRDB .ir 文件
│       └── irdb/            # 内置 IRDB 备份
└── src/
    ├── main.cpp             # 入口, 全局对象 + setup/loop
    ├── Contexts/            # GlobalContext (单例, 配置), SelectionContext (菜单状态)
    ├── Enums/               # SelectionModeEnum (8 项主菜单)
    ├── Models/              # 数据模型 (Remote, Command, FavoriteRemote 等)
    ├── Data/                # 内置 IRDB 数据 (Database.h, RemoteCommands.h 等)
    ├── Repositories/        # 数据访问层
    ├── Services/            # 业务服务 (核心)
    │   ├── InfraredService.*        # 原项目1 IR 发射 (内置库用)
    │   ├── SdConfigService.*        # SD 卡挂载 + config.json 读写
    │   ├── IRextService.*           # IRext .bin 加载/ir_decode/枚举状态机/AC 参数
    │   ├── IRLearnService.*         # IR 接收/学习/存储/播放/列表
    │   ├── WebTerminalService.*     # SoftAP + Web 终端 + TCP 模式 B
    │   ├── SdService.* / FileService.*  # 原项目1 SD/文件访问
    │   ├── LedService.* / RemoteService.* / ManufacturerService.* / ProductService.*
    │   └── ...
    ├── Selections/          # 菜单/界面渲染 (每个 Selection 一个 cpp/h)
    │   ├── ModeSelection.*          # 主菜单 8 项
    │   ├── IRextEnumeratorSelection.*  # IRext 枚举界面 (列表+命中标记+状态栏)
    │   ├── AcPanelSelection.*          # 空调面板 (大字温度+5项参数行)
    │   ├── IRLearnSelection.*          # IR 学习界面 (Start+列表+倒计时+捕获)
    │   ├── SettingsSelection.*         # 设置菜单 (引脚/Web/TCP, 6行可见滚动)
    │   └── ... (原项目1 的 Selection 不改动)
    ├── Controllers/         # 控制器 (薄封装, 调用 Selection + Service)
    ├── Views/CardputerView.*# 渲染基类, Display 静态指针 (public 供 Selection 直接渲染)
    ├── Inputs/CardputerInput.*  # 键盘输入
    ├── Utils/               # MakeHexUtils, StringUtils
    ├── Dispatchers/AppDispatcher.*  # 顶层调度, 注册所有 Service/Selection/Controller
    └── ir_decode/           # IRext C 库 (10 个 .c + 12 个 .h, 不改动)
```

## 架构和约束

### 关键架构原则

- **集中数据存储**: 所有程序相关数据 (配置/IRext bin/学习码/ir 文件/IRDB 备份) **必须**集中在 SD 卡 `/IRRemote/` 目录下, **禁止**散落 SD 卡根目录 (用户决策, 便于整文件夹备份迁移)
- **MVC 分层**: Contexts (状态) → Controllers (调度) → Selections (界面) → Services (业务) → Repositories (数据), 原项目1 已建立的分层, 新增模块严格遵循
- **配置可改+持久化**: IR 引脚/Web 开关/TCP 开关等在 SETTINGS 菜单改, Save to SD 写入 `/IRRemote/configs/config.json`, 启动时自动加载
- **双 UI 共存**: TFT 主控 (Cardputer 屏幕 + 键盘) + Web 终端 (SoftAP `CardputerADV`/密码 `12345678`/IP `192.168.4.1`, 黑底绿字), 两者命令系统共享 `WebTerminalService::handleCommand()`

### 主菜单 8 项 (SelectionModeEnum)

| 索引 | 菜单项 | 来源 | 功能 |
|------|--------|------|------|
| 0 | SCANNER | 项目1 | 扫描匹配遥控器 |
| 1 | FAVORITES | 项目1 | 收藏的遥控器 |
| 2 | READ FILES | 项目1 | 读 SD 卡 `/IRRemote/ir_files/` 下的 .ir |
| 3 | ALL_REMOTES | 项目1 | 浏览内置 IRDB (3498 个遥控器) |
| 4 | IREXT ENUM | 项目2 | IRext .bin 枚举测试 |
| 5 | IR LEARN | 项目2 | 红外码学习/播放/删除 |
| 6 | AC PANEL | 项目2 | 空调参数面板 (TFT 全屏大字) |
| 7 | SETTINGS | 新增 | 引脚配置/Web/TCP 开关/保存 |

### IR 引脚配置 (默认值, 可在 SETTINGS 改)

| 引脚用途 | 默认 GPIO |
|----------|-----------|
| 内置 IR 发送 (板载 LED) | 44 |
| 外置 IR 发送 (扩展板) | 6 |
| IR 接收 | 39 |
| SD CS/CLK/MISO/MOSI | 12/40/39/14 |
| 板载 LED | 21 |

### Web 终端命令系统 (WebSocket / 串口 / TCP 共用)

```
start / next / hit / resend / skip / goto <n> / status / list
temp <16-30> / temp+ / temp- / fan <0-3> / swing on/off / mode <0-4>
setac <t> <m> <f> [sw] [pw] / off / settv <kc> / setcat <c> <s>
ir internal / ir external / ir status
learn / learn save <名称> / learn cancel / learn stop / learn list / learn play <id> / learn delete <id>
help
```

## 编码规范

### 命名

- 类: PascalCase (`IRextService`, `CardputerView`)
- 文件: PascalCase 与类名一致 (`IRextService.h` / `IRextService.cpp`)
- 函数/变量: camelCase (`loadBinList`, `enumState`)
- 宏/常量: SCREAMING_SNAKE_CASE (`SD_ROOT_DIR`, `WEB_AP_SSID`)
- enum class: PascalCase + 值 SCREAMING (`IRExtEnumState::RUNNING`)

### 命名空间

- `contexts` / `controllers` / `services` / `selections` / `views` / `inputs` / `models` / `repositories` / `enums` / `dispatchers` / `utils`
- 头文件中用 `using namespace xxx;` 简化, cpp 中保持显式 `namespace xxx { ... }`

### TFT 渲染规范 (重要, UI 不再混乱的关键)

- **必须**用 `CardputerView::Display` 静态指针 (public), 不要直接 `M5Cardputer.Display.xxx()`
- **字体**: initialise() 已设置 `Orbitron_Light_24`, 所有 Selection 共用, 不要 `setTextFont(0)` 切回默认字体
- **字号**: 用项目1 的小数宏 (`TEXT_TINY=0.45`, `TEXT_SMALL=0.5`, `TEXT_MEDIUM=0.55`, `TEXT_WIDE=0.7`, `TEXT_LARGE=0.95`, `TEXT_BIG=1`), **禁止**用整数 `setTextSize(1)`
- **Datum**: `middle_center` (居中, setCursor 的 x/y 是文字中心) 用于标题/单行; `middle_left` (setCursor 的 x 是左边, y 是垂直中心) 用于左右布局的列表项
- **布局坐标**: 顶栏 28px 高 (startY=14 居中), 列表区 startY=36 起, 底栏 height-12 居中, 行高根据字号选 (TEXT_TINY 用 rowH=14)
- **选中底纹**: `fillRoundRect(x, y, w, h, DEFAULT_ROUND_RECT, RECT_COLOR_DARK)` + `drawRoundRect(..., PRIMARY_COLOR)`
- **颜色**: `BACKGROUND_COLOR` (黑), `PRIMARY_COLOR` (粉红), `RECT_COLOR_DARK` (深灰底纹), `TEXT_COLOR` (米白)

### 全局对象构造约束 (重要, boot loop 教训)

- **禁止**在文件作用域用 `static AsyncWebServer webServer(80);` 等网络对象, 它们在 `main()` 之前构造, 此时 WiFi 未初始化会触发 boot loop
- **必须**改为指针 `static AsyncWebServer* webServer = nullptr;`, 在 `begin()` 中 `webServer = new AsyncWebServer(80);` 动态创建
- 同样适用于 `AsyncWebSocket` / `DNSServer` / `WiFiServer` / `WiFiClient`

### SD 卡 SPI 约束

- `SPIClass` **必须**作为 Service 的**成员变量**, 不能是 `begin()` 内的局部变量 (函数返回后析构, SD 库持有引用会崩)
- 参考 `SdConfigService::sdSpi` 与原项目1 `SdService::sdCardSPI` 的写法

### 分区表约束

- M5Cardputer Flash **只有 8MB**, 分区表 `offset + size` 总和**禁止超过 0x800000**, 否则第二阶段 bootloader 校验失败触发无声 boot loop (release 日志下不打印错误)
- `otadata` 分区大小**必须**是 `0x2000` (8KB), 不能自定义
- `platformio.ini` 中**必须**用 `board_upload.flash_size = 8MB` (不是 `board_build.flash_size`, 后者不会正确配置 esptool)

### 编译相关

- `lib_ldf_mode = chain+` 必须开, 否则 IRext C 库的头文件找不到
- `-Wl,--allow-multiple-definition` 必须加, IRremote 在多 .cpp 中 include 会有内联函数重定义
- base64 库 `<avr/pgmspace.h>` 在 ESP32 上要改为 `<pgmspace.h>` (用 sed patch)
- `IR_SEND_PIN` **不要**在 build_flags 定义, 这样 `IrSender.sendPin` 可运行时切换内/外置引脚

## 注意事项

### 重要风险点

- **修改分区表后必须 `erase_flash`**: 否则旧分区表残留导致启动失败
- **修改 `WebTerminalService` 静态对象**: 必须保持指针模式, 改回静态对象会立即触发 boot loop
- **修改 `SdConfigService::begin`**: `SPIClass sdSpi` 必须保持成员变量, 改回局部变量会崩
- **修改 IR 引脚默认值**: 同步改 `GlobalContext` 默认值与 `sd_card_template/IRRemote/configs/config.json`, 否则首次启动无 SD 卡时与有 SD 卡时行为不一致
- **修改 SelectionModeEnum 顺序**: 同步改 `ModeSelection::getSelectionModeToString/Description` 的 switch case, 否则菜单显示 UNKNOWN

### 禁止操作

- **禁止**修改 `src/ir_decode/` 下任何文件 (IRext C 库, 上游不改动)
- **禁止**修改 `upload_bins.py` (模式 B 兼容性依赖)
- **禁止**在 `setup()` 之前调用 `WiFi.*` / `SD.*` / `IrSender.sendRaw()` (硬件未初始化)
- **禁止**用 `M5Cardputer.Display.setTextSize(整数)` 渲染 Selection 界面 (会破坏字体规范, 导致文字超出/重叠)
- **禁止**在 `Selection` 渲染中用默认字体 (`setTextFont(0)`), 必须保持 `Orbitron_Light_24`

### 调试技巧

- 启动日志: `main.cpp` 的 `bootLog()` 会同步输出到 Serial + TFT, 12 行可见
- 串口命令: 115200 baud, 与 Web 终端命令系统共用 `handleCommand()`, 可在 PC 端直接调试
- Web 终端: 连 AP `CardputerADV`/`12345678`, 浏览器访问 `192.168.4.1`
- TFT 截图: 用 VLM (`z-ai vision`) 分析 UI 排版问题, 比人工肉眼判断准确

## 当前任务

### 已完成 (v1.0.0)

- ✅ 整合 Ultimate-Remote + IRext-AtomS3-Enumerator
- ✅ 8 项扁平主菜单
- ✅ SD 卡 `/IRRemote/` 集中存储 + config.json 自动加载
- ✅ 引脚可配置 (默认 GPIO44/39, SETTINGS 菜单可改 + 保存)
- ✅ Web 终端 (黑底绿字, SoftAP + WebSocket + TCP 模式 B)
- ✅ 启动 boot loop 修复 (3 个根因: 静态网络对象 + SPIClass 局部变量 + 分区表超 8MB)
- ✅ UI 排版修复 (统一字体规范, 4 个新 Selection 不再文字重叠)

### 待用户测试反馈

- ⏳ 主菜单导航流畅度
- ⏳ SETTINGS 改引脚并 Save to SD, 重启后是否加载新值
- ⏳ Web 终端手机访问是否正常 (AP 连接 / WebSocket / 命令执行)
- ⏳ IR LEARN 学习 + 回放是否正常 (需外置 IR 接收头接 GPIO39)
- ⏳ IREXT ENUM 枚举发射 (需 SD 卡 `/IRRemote/irext_bins/` 放 .bin 文件)
- ⏳ AC PANEL 空调面板 (需先在 IREXT ENUM 加载某 bin)

### 后续可迭代方向

- 📋 IR 学习界面字符输入改用 StringPromptSelection (当前简化版)
- 📋 AC PANEL 增加扫码风/温度曲线可视化
- 📋 Web 终端增加已学码列表的批量管理 UI
- 📋 IREXT ENUM 增加按品牌/类别筛选 bin 文件
- 📋 多语言支持 (当前中英混排)

## 延伸阅读

- @MEMORY.md — 踩坑经验总结 (boot loop 三连根因 / UI 排版教训 / 库兼容性陷阱)
- @sd_card_template/README.md — SD 卡目录结构详细说明
- @README.md — 完整功能介绍与使用指南
- @/home/z/my-project/download/FLASH_GUIDE.md — 烧录步骤 (含 erase_flash)
