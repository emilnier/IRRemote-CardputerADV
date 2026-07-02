# SD Card Layout for CardputerADV

所有程序相关数据集中在 SD 卡的 `/IRRemote/` 文件夹下, **禁止散落 SD 卡根目录**.
将整个 `IRRemote/` 目录拷贝到 SD 卡根目录即可使用, 整个文件夹可便捷备份迁移.

```
SD 卡根目录/
└── IRRemote/                          ← 所有数据集中于此
    ├── configs/
    │   └── config.json                ← 程序配置 (引脚/Web/TCP开关等, 设置菜单可改并保存)
    ├── irext_bins/                    ← IRext .bin 枚举文件 (用 upload_bins.py prepare 生成)
    │   └── (cat_sub_xxx.bin)
    ├── learned/                       ← 红外学习保存的 .raw 文件
    │   ├── index.json                 ← 学习码索引 (id/name/file/frequency)
    │   └── ir_NNNN.raw                ← 原始时序数据
    ├── ir_files/                      ← Flipper-IRDB 的 .ir 文件 (项目1原功能)
    │   └── (*.ir)
    └── irdb/                          ← 内置 IRDB 备份目录 (可选)
```

## 配置文件 config.json 字段说明

| 字段             | 类型    | 默认 | 说明                                              |
| ---------------- | ------- | ---- | ------------------------------------------------- |
| ir_tx_pin        | int     | 44   | 内置 IR 发送引脚 (Cardputer 板载 IR LED = GPIO44) |
| ir_tx_ext_pin    | int     | 6    | 外置 IR 发送引脚 (扩展板, 默认 GPIO6)             |
| ir_rx_pin        | int     | 39   | IR 接收引脚 (默认 GPIO39)                         |
| ir_output_mode   | int     | 0    | 0=内置 IR LED; 1=外置扩展板                       |
| web_enabled      | bool    | true | 启动 SoftAP+Web 终端 (SSID: CardputerADV)         |
| tcp_enabled      | bool    | true | 启动 TCP 模式 B (端口 8080, 兼容 upload_bins.py)  |
| sd_cs_pin        | int     | 12   | SD 卡 SPI CS 引脚                                 |
| sd_clk_pin       | int     | 40   | SD 卡 SPI CLK 引脚                                |
| sd_miso_pin      | int     | 39   | SD 卡 SPI MISO 引脚                               |
| sd_mosi_pin      | int     | 14   | SD 卡 SPI MOSI 引脚                               |
| led_pin          | int     | 21   | 板载 LED 引脚                                     |

## 首次使用

1. 把 `sd_card_template/IRRemote/` 整个目录拷贝到 SD 卡根目录
2. SD 卡插入 Cardputer, 烧录固件, 启动后自动挂载并加载 `config.json`
3. 配置在 Cardputer 的 `SETTINGS` 菜单中可改, 改后选 `Save to SD` 保存

## IRext .bin 文件准备 (模式A 离线枚举)

```bash
# 用项目根目录下的 upload_bins.py (来自 IRext-AtomS3-Enumerator)
python3 upload_bins.py prepare \
    --db irext_db_20260519_sqlite3.db \
    --bin-dir irext-binaries_20260519/irext-binaries_20260519 \
    --brand 格力 --cat 1 \
    --out /path/to/SD/IRRemote/irext_bins
```

文件名格式 `<cat>_<sub>_<序号>.bin` (与原 IRext-AtomS3-Enumerator 项目一致, 兼容)。

## IRext 联机模式 B (TCP 推送)

```bash
# Cardputer 启动后连上 AP "CardputerADV" (密码 12345678)
python3 upload_bins.py remote \
    --db irext_db_20260519_sqlite3.db \
    --bin-dir irext-binaries_20260519/irext-binaries_20260519 \
    --brand TCL --cat 0 \
    --host 192.168.4.1 --type tv --keycode 0
```

## 红外学习

1. 在 Cardputer TFT 上选 `IR LEARN` → `Start Learn` (或在 Web 终端输入 `learn`)
2. 用任意遥控器对准 IR 接收头 (GPIO39) 按键
3. 30s 内捕获到后输入名称保存
4. 已学码保存在 `/IRRemote/learned/ir_NNNN.raw` 和 `index.json`
