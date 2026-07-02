# CardputerADV 烧录说明 (重要更新)

## ⚠️ 根本原因已找到

之前的 boot loop (`rst:0x3 RTC_SW_SYS_RST`) 是因为 **分区表超出 8MB Flash 范围**：
- 旧分区表定义了 12MB 分区（app0 5MB + app1 5MB + spiffs 1MB + coredump 1MB）
- 但 M5Cardputer 只有 8MB Flash
- 第二阶段 bootloader 校验分区表时发现分区超出 Flash 大小 → 调用 `esp_restart()` → 无声 boot loop

**已修复**：新分区表总计恰好 8MB（app0 7.2MB + spiffs 1MB + nvs/otadata 28KB），不再超出。

## 烧录步骤 (必须按顺序)

### 第1步: 全片擦除 (重要!)

之前烧过错误分区表的设备，必须先全片擦除，否则残留的旧分区表会导致问题：

```bash
esptool --chip esp32s3 --port COM3 --baud 921600 erase_flash
```

Windows 把 `COM3` 换成你的实际串口，Linux/Mac 通常是 `/dev/ttyACM0`。

### 第2步: 烧录 factory.bin

```bash
esptool --chip esp32s3 --port COM3 --baud 921600 write_flash 0x0 CardputerADV-factory.bin
```

**关键**：偏移地址必须是 `0x0`，因为 factory.bin 包含 bootloader + partitions + app0 三部分。

### 第3步: 验证启动

打开串口监视器 (115200 baud)，应看到：

```
========== CardputerADV booting ==========
[BOOT] INIT: M5Cardputer init
[SETUP] display.initialise()
[SETUP] sdConfigService.begin()
[SETUP] SD mount: OK (或 FAILED 如果无SD卡)
[SETUP] sdConfigService.loadConfig()
[SETUP] infraredService.begin()
[SETUP] irextService.begin()
[SETUP] irextService.loadBinList()
[SETUP] learnService.begin()
[SETUP] webTerminalService.bind()
[SETUP] webTerminalService.begin()
[*] AP started  SSID: CardputerADV  IP: 192.168.4.1
[*] Web terminal: http://192.168.4.1
[*] TCP port: 8080 (mode B)
[SETUP] web started
[SETUP] all done
```

TFT 屏也会同步显示启动步骤。

## 备选: 用 PlatformIO 烧录

```bash
cd CardputerADV
pio run -e cardputer-adv -t erase     # 先擦除
pio run -e cardputer-adv -t upload --upload-port COM3
```

PlatformIO 会自动处理偏移地址。

## 备选: 手动分别烧三个 bin

```bash
cd CardputerADV/.pio/build/cardputer-adv/

esptool --chip esp32s3 --port COM3 --baud 921600 write_flash \
  0x0     bootloader.bin \
  0x8000  partitions.bin \
  0x10000 firmware.bin
```

## SD 卡准备 (可选但推荐)

把 `sd_card_template/IRRemote/` 整个目录拷贝到 SD 卡根目录。无 SD 卡也能启动，但 IRext 枚举/红外学习/配置保存功能会失效。

## Web 终端访问

烧录后 Cardputer 启动 AP：
- SSID: `CardputerADV`
- 密码: `12345678`
- IP: `192.168.4.1`

手机连上后浏览器自动弹出，或手动访问 `http://192.168.4.1`。

## 如果还是 boot loop

1. 确认执行了 `erase_flash` 全片擦除
2. 确认烧录时偏移是 `0x0` (factory.bin) 或分别烧三个 bin 到正确偏移
3. 把串口最后几行输出发给我
