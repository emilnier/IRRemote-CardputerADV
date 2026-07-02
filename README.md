# CardputerADV — Ultimate-Remote × IRext-AtomS3-Enumerator 整合固件

> 在 M5Cardputer 上同时拥有: ① Ultimate-Remote 的内置 IRDB (3498 个遥控器/636 厂家/3 万条指令) + SD 卡 .ir 文件支持 + 扫描/收藏功能; ② IRext-AtomS3-Enumerator 的红外码学习 + .bin 解码枚举 + 空调参数面板 + 黑底绿字 Web 终端 + TCP 联机推送。

## 整合来源

| 功能模块                | 来源项目                          | 状态 |
| ---------------------- | --------------------------------- | ---- |
| 内置 IRDB 浏览/扫描/收藏 | Ultimate-Remote                  | ✅ 完整保留 |
| SD 卡 `.ir` 文件读取     | Ultimate-Remote                  | ✅ 完整保留 |
| IRext `.bin` 解码与枚举  | IRext-AtomS3-Enumerator          | ✅ 移植 |
| 红外码学习 (接收+存储+发射) | IRext-AtomS3-Enumerator          | ✅ 移植 |
| 空调参数面板 (温度/模式/风速/扫风) | IRext-AtomS3-Enumerator  | ✅ 移植 (TFT 全屏面板) |
| 黑底绿字 Web 终端       | IRext-AtomS3-Enumerator          | ✅ 移植 |
| TCP 联机模式 B (upload_bins.py) | IRext-AtomS3-Enumerator   | ✅ 移植 |
| 内/外置 IR 输出切换     | IRext-AtomS3-Enumerator          | ✅ 移植 |
| WiFi 信道拥挤分析       | IRext-AtomS3-Enumerator          | ❌ 舍弃 (用户决策) |

## 运行环境

- **硬件**: M5Cardputer (M5Stack StampS3, ESP32-S3 240MHz, 8MB Flash, 320KB RAM)
- **框架**: PlatformIO + Arduino
- **目标 env**: `cardputer-adv` (默认) 或 `m5stack-stamps3` (稳定版)

## 编译烧录

```bash
# 编译
pio run -e cardputer-adv

# 烧录固件 (替换 <PORT> 为实际串口, 如 /dev/ttyACM0)
pio run -e cardputer-adv -t upload --upload-port <PORT>

# 监视串口
pio device monitor -p <PORT> -b 115200
```

## SD 卡准备

1. 将 `sd_card_template/IRRemote/` 整个目录拷贝到 SD 卡根目录
2. 详细说明见 [`sd_card_template/README.md`](sd_card_template/README.md)
3. 所有程序相关数据集中在 `/IRRemote/` 下, **不散落根目录**, 便于整文件夹备份迁移

```
SD 卡根目录/
└── IRRemote/
    ├── configs/config.json       ← 引脚/Web/TCP 配置 (设置菜单可改)
    ├── irext_bins/               ← IRext .bin 枚举文件
    ├── learned/                  ← 红外学习保存的 .raw 与 index.json
    ├── ir_files/                 ← Flipper-IRDB .ir 文件
    └── irdb/                     ← (可选) IRDB 备份
```

## 主菜单 (Cardputer TFT, 8 项)

| 菜单项         | 功能                                   |
| -------------- | -------------------------------------- |
| SCANNER        | 扫描匹配遥控器 (项目1原功能)            |
| FAVORITES      | 已收藏的遥控器                          |
| READ FILES     | 从 SD 卡 `/IRRemote/ir_files/` 读 .ir  |
| ALL REMOTES    | 浏览所有内置遥控器 (3498 个)            |
| IREXT ENUM     | IRext .bin 枚举测试 (项目2移植)         |
| IR LEARN       | 红外码学习 (捕获/保存/发射/列表)        |
| AC PANEL       | 空调参数面板 (TFT 全屏大字)             |
| SETTINGS       | 引脚配置 + Web/TCP 开关 + 保存到 SD     |

## IRext 枚举界面 (TFT)

| 按键            | 功能                       |
| --------------- | -------------------------- |
| ↑ / ↓           | 翻 bin 列表                |
| OK              | 发射当前 + 下一条           |
| SPACE           | 标记命中 + 下一条           |
| `R`             | 重发当前                   |
| `S`             | 跳过 (不发射)              |
| `G`             | 回到第 1 条                |
| ← (返回) / `;`  | 退出枚举界面                |

## 空调面板 (TFT 全屏)

| 按键            | 功能                       |
| --------------- | -------------------------- |
| ← / →           | 切换当前选中项 (温度/模式/风速/扫风/电源/发送) |
| ↑ / ↓           | 调整当前项的值             |
| OK              | 发送当前 AC 状态           |
| `+` / `-`       | 温度 +/- 快捷键            |
| `P`             | 电源切换                   |
| ← (返回)        | 退出                       |

## IR 学习界面 (TFT)

1. 选 `IR LEARN` → 选 `Start Learn` 进入学习模式 (30s 超时)
2. 用遥控器对准 IR 接收头 (默认 GPIO39) 按键
3. TFT 显示 `CAPTURED!` 后输入名称, 按 OK 保存
4. 列表中按 OK 发射, 按 SPACE 删除

## 黑底绿字 Web 终端

Cardputer 启动后默认同时启动 SoftAP:
- **SSID**: `CardputerADV`
- **密码**: `12345678`
- **IP**: `192.168.4.1`

手机连上 AP 后浏览器自动弹出 (或手动访问 `http://192.168.4.1`), 即可看到黑底绿字终端, 可:
- 快捷按钮: start/next/hit/resend/skip/status/list/help
- 空调参数面板: 电源/温度/模式/风速/扫风
- IR 输出切换: 内部 / 外部
- 红外学习: 开始/停止/保存/列表/发射/删除
- 命令输入框 (支持历史 ↑↓)

在 `SETTINGS` 菜单可关闭 Web 终端以省电。

## 命令行命令 (Web 终端 / 串口 共用)

```
# 枚举
start / next / hit / resend / skip / goto <n> / status / list

# 空调
temp <16-30> / temp+ / temp-
fan <0-3> / fan+ / fan-
swing on/off
mode <0-4> / mode cool/heat/auto/fan/dry
off
setac <t> <m> <f> [sw] [pw]

# IR 输出
ir internal / ir external / ir status

# IR 学习
learn / learn save <名称> / learn cancel / learn stop
learn list / learn play <id> / learn delete <id>

# 其他
settv <keycode>      # 切换 TV 按键模式
setcat <cat> <sub>   # 手动覆盖 category/sub_category
help
```

## TCP 模式 B (兼容 upload_bins.py)

详细使用见原 IRext-AtomS3-Enumerator 项目。CardputerADV 默认开启 TCP 端口 8080, 兼容原协议:

```bash
python3 upload_bins.py remote \
    --db irext_db_*.db \
    --bin-dir irext-binaries_*/ \
    --brand TCL --cat 0 \
    --host 192.168.4.1 --type tv --keycode 0
```

## 引脚配置

默认值 (可在 `SETTINGS` 菜单改并保存到 SD 卡):

| 引脚用途             | GPIO | 说明                          |
| -------------------- | ---- | ----------------------------- |
| 内置 IR 发送          | 44   | Cardputer 板载 IR LED         |
| 外置 IR 发送          | 6    | 扩展板 (5V 供电)              |
| IR 接收              | 39   | 外置 IR 接收头 (3.3V 供电)    |
| SD 卡 CS / CLK / MISO / MOSI | 12 / 40 / 39 / 14 | Cardputer 板载 SD 卡槽 |
| 板载 LED             | 21   | 状态指示                      |

## 与原项目的差异

### 相对 Ultimate-Remote 的修改
1. `SelectionModeEnum` 增加 `IREXT / LEARN / AC_PANEL / SETTINGS` 四项
2. `ModeSelection` 增加新项的标题与描述
3. `GlobalContext` 增加 IRext/Learn/Web/SD 卡路径相关配置
4. `AppDispatcher` 注册新 Service/Selection/Controller, 扩展 `run()` 处理新菜单项
5. `main.cpp` 修复了原变量遮蔽 bug (局部 display/input/dispatcher 遮蔽全局)
6. `platformio.ini` 增加 IRremote/ArduinoJson/Base64/ESPAsyncWebServer/AsyncTCP 依赖, 自定义 8MB 分区表
7. 新增 `src/ir_decode/` (IRext C 库 10 个 .c + 12 个 .h, 不改动)
8. 新增 `src/Services/` 五个服务: SdConfigService / IRextService / IRLearnService / WebTerminalService (TcpPushService 合并到 WebTerminalService)
9. 新增 `src/Selections/` 四个: IRextEnumeratorSelection / IRLearnSelection / AcPanelSelection / SettingsSelection
10. 新增 `src/Controllers/` 四个: IRextController / IRLearnController / AcPanelController / SettingsController

### 相对 IRext-AtomS3-Enumerator 的修改
1. 单文件 `main.cpp` (~1600 行) 拆分为 MVC 架构 (Contexts/Controllers/Services/Selections)
2. LittleFS 改为 SD 卡集中存储 (路径 `/IRRemote/`)
3. WiFi 信道扫描模块舍弃
4. IR 引脚默认值改为 GPIO44/39 (Cardputer 板载), 可在 TFT 设置菜单改
5. 命令系统整合: 串口/WebSocket/TCP 共用 `handleCommand()`, 通过 `WebTerminalService` 统一处理

## 编译产物

```
Flash: 73.2% (used 3836053 bytes from 5242880 bytes)   ← app0 分区 5MB
RAM:   19.9% (used 65120 bytes from 327680 bytes)
```

## 许可证

继承自两个原项目:
- Ultimate-Remote: 见 `LICENSE`
- IRext: 见 `src/ir_decode/` 各文件头 (MIT)

## 致谢

- [Ultimate-Remote](https://github.com/geo-tp/Ultimate-Remote) by geo-tp
- [IRext Opensource](https://opensource.irext.net)
- [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB)
- [IRDB](https://github.com/probonopd/irdb) by probonopd
