# CardputerADV 踩坑经验记忆

> 本文件记录本次整合移植任务中遇到的关键报错/逻辑陷阱/弯路/最终有效解决方案, 作为项目记忆防止重复踩坑。
>
> **最后更新**: 2026-07-01
> **状态**: v1.0.0 实机可启动, UI 排版已修复

---

## 一、启动 boot loop 三连根因 (最难排查的一关)

### 现象
烧录后串口循环输出 `rst:0x3 (RTC_SW_SYS_RST)` + `Saved PC:0x403cdb0a`, **完全无任何应用层日志** (连 `Serial.begin()` 后的第一行都看不到), TFT 黑屏, 无限重启。

### 弯路 1: 误以为是 `firmware.bin` 烧录偏移错误
- **尝试**: 用 `esptool merge-bin` 合成 factory.bin (bootloader@0x0 + partitions@0x8000 + firmware@0x10000), 一次性烧到 0x0
- **结果**: 依然 boot loop, 说明不是偏移问题
- **教训**: factory.bin 烧 0x0 是正确做法, 但本次崩溃根因不在此

### 弯路 2: 误以为是 `SdConfigService` 的 SPIClass 局部变量
- **发现**: `SdConfigService::begin()` 中 `SPIClass sdSpi(HSPI);` 是局部变量, 函数返回后析构, SD 库持有引用会崩
- **修复**: 把 `sdSpi` 改为 `SdConfigService` 成员变量 (与原项目1 `SdService::sdCardSPI` 一致)
- **结果**: 依然 boot loop, 但这是一个真实 bug, 修了没错
- **教训**: 这个 bug 确实存在, 但不是本次 boot loop 的根因

### 弯路 3: 误以为是 `WebTerminalService` 的静态网络对象
- **发现**: `static AsyncWebServer webServer(80);` 等静态对象在 `main()` 之前构造, 此时 WiFi 未初始化, 构造时调用 WiFiClass 内部状态触发异常
- **修复**: 改为指针 `static AsyncWebServer* webServer = nullptr;`, 在 `begin()` 中 `new` 动态创建
- **结果**: 依然 boot loop, 但这又是一个真实 bug
- **教训**: ESP32 项目中所有 `AsyncWebServer` / `AsyncWebSocket` / `DNSServer` / `WiFiServer` / `WiFiClient` **禁止用静态对象**, 必须用指针在 `setup()` 之后创建

### 真正根因: 分区表超出 8MB Flash
- **关键观察**: 串口完全无 `[BOOT]` 日志, 说明崩溃发生在 `setup()` **之前** (全局对象构造阶段或更早)
- **联网搜索**: `rst:0x3 RTC_SW_SYS_RST Saved PC:0x403cdb0a` 完全匹配 MicroPython issue #17759 — 分区表超出实际 Flash 大小
- **机制**: 第二阶段 bootloader 读取分区表, 校验每个分区 `offset + size` 不超出 Flash, 发现超出 → 调用 `esp_restart()` → 触发 RTC watchdog (`rst:0x3`) → release 级别日志下不打印错误 → 无声 boot loop
- **`Saved PC:0x403cdb0a`**: 在 IRAM `0x403cc700~0x403cf10c` 范围内, 正是 bootloader 分区校验代码段
- **我的错误**: `partitions.csv` 定义了 app0 5MB + app1 5MB + spiffs 1MB + coredump 1MB = **12MB**, 但 M5Cardputer 只有 8MB Flash
- **修复**: 重写分区表为 nvs(20KB) + otadata(8KB) + app0(7.2MB) + spiffs(1MB) = 恰好 8MB

### 配套修复: `board_upload.flash_size`
- **陷阱**: PlatformIO 中 `board_build.flash_size` 不会正确配置 esptool, 必须用 `board_upload.flash_size`
- **来源**: platform-espressif32 issue #947
- **修复**: `platformio.ini` 加 `board_upload.flash_size = 8MB` + `board_upload.maximum_size = 8388608`

### 配套修复: `otadata` 分区大小
- **陷阱**: `otadata` 分区大小**必须**是 `0x2000` (8KB), 自定义会报 `otadata partition must have size = 0x2000`
- **修复**: 分区表中 `otadata, data, ota, 0xe000, 0x2000`

### 最终有效方案 (三连击)

1. **分区表** 不超 8MB, `otadata` 用 0x2000
2. **`platformio.ini`** 用 `board_upload.flash_size = 8MB`
3. **`SdConfigService`** 的 `SPIClass` 改成员变量
4. **`WebTerminalService`** 所有网络对象改指针 + `begin()` 中 `new`
5. **`erase_flash`** 全片擦除后烧录 factory.bin 到 0x0

### MEMORY 凝练 (防止再踩)

> **ESP32-S3 boot loop + 完全无串口日志 = 崩溃在 setup() 之前, 优先排查: ① 分区表是否超 Flash ② 是否有静态网络对象 ③ SPIClass 是否局部变量**
>
> **`rst:0x3 RTC_SW_SYS_RST` + `Saved PC:0x403cdb0a` = 第二阶段 bootloader 分区校验失败, 用 `pio run -v` 看具体分区错误, release 日志会隐藏**
>
> **改分区表/升级 core 版本后必须 `esptool erase_flash` 全片擦除**

---

## 二、Windows 编译 GBK 解码错误

### 现象
Windows 中文系统编译报 `UnicodeDecodeError: 'gbk' codec can't decode byte 0xaa in position 17: illegal multibyte sequence`, 在 `_parse_partitions` 读取 `partitions.csv` 时崩溃。

### 根因
`partitions.csv` 和 `platformio.ini` 含中文注释, Windows 中文 Python 默认用 GBK 解码 UTF-8 字节。

### 修复
把 `partitions.csv` 和 `platformio.ini` 改为**纯 ASCII 注释** (英文)。

### MEMORY 凝练

> **Windows 中文系统 PlatformIO 配置文件 (`platformio.ini` / `partitions.csv`) 必须纯 ASCII, 中文注释会触发 GBK 解码错误**

---

## 三、IRremote 库多文件 include 链接冲突

### 现象
链接报 `multiple definition of IRsend::sendFAST(unsigned char, int)` 等大量 IRremote 内联函数重定义错误。

### 根因
IRremote 库是 header-only 风格, `IRSend.hpp` / `IRReceive.hpp` 等内联函数在多个 .cpp 中 `#include <IRremote.hpp>` 时, 每个翻译单元都生成一份定义, 链接时冲突。

### 弯路
- **尝试**: 把所有 IR 操作集中到 `InfraredService.cpp` 单文件 include — 但 `IRextService` 用 `IrSender.sendRaw`, `IRLearnService` 用 `IrReceiver.decode`, `WebTerminalService` 也调用 IR, 无法集中

### 最终方案
`platformio.ini` 加 build_flag `-Wl,--allow-multiple-definition`, 让链接器允许重复定义 (取第一个)。

### MEMORY 凝练

> **IRremote + 多 .cpp include 必须加 `-Wl,--allow-multiple-definition`**, 否则链接报大量 `multiple definition of IRsend::*` 错误

---

## 四、IRext C 库 `ir_lib_free_inner_buffer` 未声明

### 现象
编译报 `error: 'ir_lib_free_inner_buffer' was not declared in this scope`。

### 根因
`ir_decode.h` 中 `extern void ir_lib_free_inner_buffer();` 被 `#if (defined BOARD_PC || defined BOARD_PC_DLL)` 包裹, 我的 `board_build` 用 `-DBOARD_ARDUINO` 所以没声明。但函数实现是存在的。

### 修复
不调用 `ir_lib_free_inner_buffer()`, 改用 `ir_close()` (内部会调用 `ir_ac_binary_close` / `ir_tv_binary_close` 完成清理)。

### MEMORY 凝练

> **IRext 库 `ir_lib_free_inner_buffer()` 在 Arduino 平台未声明 (被 BOARD_PC 宏包裹), 用 `ir_close()` 代替清理**

---

## 五、ESPAsyncWebServer v3 API 变更

### 现象
编译报 `no matching function for call to 'AsyncWebSocket::textAll(std::__cxx11::basic_string<char>&)'` 和 `send_P is deprecated`。

### 根因
ESPAsyncWebServer v3 (ESP32Async fork) API 变更:
- `textAll(std::string)` 不再支持, 必须用 `textAll(const char*)` / `textAll(const String&)` / `textAll(uint8_t*, size_t)`
- `send_P(int, const String&, const char*)` deprecated, 改用 `send(int, const String&, const char*)`

### 修复
- `ws->textAll(String(line.c_str()) + "\n")` 用 `String` 包装
- `req->send(200, "text/html", WEB_HTML)` 不用 `send_P`

### MEMORY 凝练

> **ESPAsyncWebServer v3 (ESP32Async fork) `textAll` 不接 `std::string`, 用 `String` 包装; `send_P` deprecated, 改 `send`**

---

## 六、base64 库 `<avr/pgmspace.h>` 不兼容 ESP32

### 现象
编译报 `fatal error: avr/pgmspace.h: No such file or directory`。

### 根因
`adamvr/base64` 库的 `Base64.cpp` 直接 `#include <avr/pgmspace.h>`, 这是 AVR 平台专用头文件, ESP32 平台用 `<pgmspace.h>` (位于 `cores/esp32/`)。

### 修复
用 sed patch 库文件:
```bash
sed -i 's|<avr/pgmspace.h>|<pgmspace.h>|g' \
  .pio/libdeps/cardputer-adv/base64/Base64.cpp \
  .pio/libdeps/cardputer-adv/base64/Base64.h
```

### MEMORY 凝练

> **`adamvr/base64` 库在 ESP32 上要 patch `<avr/pgmspace.h>` → `<pgmspace.h>`, 每次清理 libdeps 重装后都要重新 patch**

---

## 七、UI 排版混乱 (字体丑陋/文字重叠/超出区域)

### 现象
用户截图反馈: TFT 上文字严重模糊、重叠、超出显示区域, 完全看不清。VLM 分析确认: 文字像素化重叠, 多行挤压, 字符超出屏幕边界。

### 根因 (三个叠加)

1. **字体不规范**: 我在 4 个新 Selection 中用 `M5Cardputer.Display.setTextSize(1)` 整数 size + 默认字体, 没遵循原项目1 `Orbitron_Light_24` 字体 + 小数 size (`TEXT_TINY=0.45` 等) 规范
2. **Datum 错误**: 原项目 `initialise()` 设了 `setTextDatum(middle_center)`, 我没理解 `setCursor(x,y)` 在该 datum 下 x/y 是文字**中心**而非左上角, 导致左右布局错位
3. **行高/起始 Y 不一致**: 原项目 `startY=30, stepY=26, rowsPerScreen=4`, 我新写的 Selection 用了不同坐标, 文字行之间相互覆盖

### 弯路
- **尝试**: 把 `setTextDatum(top_left)` 加到列表渲染开头 — 报错 `top_left was not declared`, 因为 M5GFX 用的是 `textdatum_t` enum, 裸 `top_left` 在外层命名空间不可见

### 最终方案

1. **`CardputerView::Display` 改为 public**, 供 Selection 直接渲染 (统一字体规范)
2. **所有 Selection 用 `CardputerView::Display->` 而非 `M5Cardputer.Display.`**
3. **字号用宏** (`TEXT_TINY` / `TEXT_LARGE` 等), **禁止**整数 size
4. **列表项用 `middle_left` datum** (setCursor 的 x 是左边, y 是垂直中心)
5. **标题/单行用 `middle_center` datum** (setCursor 的 x/y 是中心)
6. **统一坐标**: 顶栏 28px (Y=14 居中), 列表 startY=36 rowH=14, 底栏 height-12

### MEMORY 凝练

> **Cardputer TFT 240x135 渲染必须: ① 用 `CardputerView::Display` 指针 ② 用 `TEXT_*` 小数 size 宏禁用整数 ③ `middle_left` datum 用于左右布局列表项, `middle_center` 用于标题 ④ 行高 rowH=14 配 TEXT_TINY 字号 ⑤ 顶栏 28px / 底栏 14px / 中间列表区**
>
> **M5GFX datum 裸用 `middle_left` / `middle_center` (原项目 initialise 已 using), 不要用 `top_left` (报未声明)**

---

## 八、main.cpp 变量遮蔽 bug (原项目1 遗留)

### 现象
原 Ultimate-Remote 的 `main.cpp` 在 `setup()` 内重新声明了局部 `display` / `input` / `dispatcher`, 遮蔽全局对象。全局 `dispatcher` 的构造函数依然在 main 前运行 (调用了 `infraredService.begin()`), 但 `dispatcher.setup()` / `dispatcher.run()` 调用的是局部对象 (未初始化的空对象)。

### 根因
原项目作者可能没注意到这个遮蔽, 因为原项目能跑 (空对象也能调 setup/run, 因为内部都用引用)。但整合后新增 Service 依赖全局对象的实际状态, 遮蔽会导致状态不一致。

### 修复
`main.cpp` 删除局部声明, 直接用全局 `dispatcher.setup()` / `dispatcher.run()`。

### MEMORY 凝练

> **原 Ultimate-Remote main.cpp 有变量遮蔽 bug, 整合时必须删除 setup() 内的局部 display/input/dispatcher 声明**

---

## 九、`firmware.bin` vs `factory.bin` 烧录陷阱

### 现象
用户直接烧 `firmware.bin` 到 0x0, 报 `Invalid image block, can't boot`。

### 根因
PlatformIO 编译的 `firmware.bin` 只是 app0 部分 (对应 0x10000 偏移), 不含 bootloader 和分区表。直接烧到 0x0 会让 ESP32 ROM 把 app0 当 bootloader 解析。

### 修复
用 `esptool merge-bin` 合成 factory.bin:
```bash
esptool --chip esp32s3 merge-bin \
  -o CardputerADV-factory.bin \
  --flash-mode dio --flash-size 8MB --flash-freq 80m \
  0x0 bootloader.bin 0x8000 partitions.bin 0x10000 firmware.bin
```
用户烧 `factory.bin` 到 0x0 即可。

### MEMORY 凝练

> **PlatformIO 的 `firmware.bin` 只能烧到 0x10000, 烧 0x0 会 boot loop. 用 `esptool merge-bin` 合成 factory.bin (bootloader+partitions+app0) 烧 0x0**

---

## 十、`coredump partition not found` 警告

### 现象
启动日志出现 `E (681) esp_core_dump_flash: No core dump partition found!`

### 处理
**不是错误**, 是警告。因为我的分区表去掉了 coredump 分区 (节省空间给 app0), ESP32 启动时找 coredump 分区没找到打印一条警告, 不影响任何功能。

### MEMORY 凝练

> **`esp_core_dump_flash: No core dump partition found!` 是警告非错误, 可忽略 (分区表去掉了 coredump)**

---

## 十一、TCP 模式 B `tcpClient` 改指针后的 `connected()` 检查

### 现象
`tcpClient` 改为指针后, `if (!tcpClient || !tcpClient->connected())` 在 `tcpClient` 未分配时 (TCP 未启用) 仍然崩。

### 修复
`loop()` 中加 `if (globalContext.getTcpEnabled() && tcpServer && tcpClient)` 三重检查, `handleTcpLine()` 开头加 `if (!tcpClient || !tcpClient->connected()) return;`。

### MEMORY 凝练

> **网络对象改指针后, 所有访问点都要 nullptr 检查, 包括 `connected()` / `available()` 等**

---

## 十二、联网搜索的价值

本次最关键的根因 (分区表超 Flash) 完全靠联网搜索定位, 凭经验根本想不到。关键搜索词:

- `ESP32-S3 boot loop rst:0x3 RTC_SW_SYS_RST Saved PC:0x403cdb0a`
- `partition table exceeds flash size ESP32 boot loop`
- `MicroPython issue 17759 partition invalid`

搜索结果直接给出 MicroPython issue #17759 完全匹配的崩溃签名, 5 分钟定位根因, 节省数小时盲目排查。

### MEMORY 凝练

> **遇到无法解释的 ESP32 boot loop, 优先联网搜索 `rst:0x?` + `Saved PC:0x????????` 组合, 通常能直接命中已知 issue**
>
> **`Saved PC` 地址在 `0x403cc700~0x403cf10c` 范围内 = 第二阶段 bootloader 代码段, 崩溃在 bootloader 不在 app**

---

## 总结: CardputerADV 整合移植踩坑时间线

| 阶段 | 踩坑 | 耗时 | 解决 |
|------|------|------|------|
| 初版编译 | IRremote 多文件 include 冲突 | 10min | `-Wl,--allow-multiple-definition` |
| 初版编译 | `ir_lib_free_inner_buffer` 未声明 | 5min | 改用 `ir_close()` |
| 初版编译 | base64 `<avr/pgmspace.h>` | 5min | sed patch |
| 初版编译 | ESPAsyncWebServer v3 API 变更 | 10min | `String` 包装 + `send` 替代 `send_P` |
| 初版编译 | Flash 超默认 3.2MB | 5min | 自定义分区表 |
| 初版烧录 | `firmware.bin` 烧 0x0 失败 | 10min | `merge-bin` 合成 factory.bin |
| Win 编译 | GBK 解码错误 | 5min | 配置文件纯 ASCII |
| Boot loop 1 | SPIClass 局部变量 | 15min | 改成员变量 (非根因, 但是真 bug) |
| Boot loop 2 | 静态网络对象 | 30min | 改指针 (非根因, 但是真 bug) |
| Boot loop 3 | 分区表超 8MB (真根因) | 1h | 联网搜索定位, 重写分区表 |
| Boot loop 3 | `board_upload.flash_size` 错 key | 10min | 改 `board_upload.*` |
| Boot loop 3 | `otadata` 大小必须 0x2000 | 5min | 改分区表 |
| 启动后 | coredump 警告 | 5min | 确认是警告非错误 |
| UI 排版 | 字体丑陋/文字重叠 | 30min | VLM 分析 + 统一字体规范 + Datum 修正 |
| **总计** | | **约 4 小时** | |

**最大教训**: 遇到完全无串口日志的 boot loop, 不要继续猜代码逻辑, **先联网搜索崩溃签名**, 90% 概率是已知 issue。其次是 **ESP32 项目禁止静态网络对象**, 这是新手最容易踩的坑。

**第二大教训**: UI 排版问题用 **VLM 看图** 比肉眼判断准确 10 倍, 用户截图反馈后第一时间用 `z-ai vision` 分析, 立即定位"文字像素化重叠/超出区域", 而不是猜测。

**第三大教训**: 移植项目时, **原项目的字体/颜色/坐标规范必须严格继承**, 新增模块的 UI 渲染要复用原项目的 `Display` 指针和字号宏, 不要自己用 `M5Cardputer.Display.setTextSize(整数)` 这类简化写法。
