#include <M5Cardputer.h>
#include <Views/CardputerView.h>
#include <Inputs/CardputerInput.h>
#include <Dispatchers/AppDispatcher.h>

using namespace dispatchers;

CardputerView display;
CardputerInput input;
AppDispatcher dispatcher(display, input);

// 启动阶段打印 + TFT 同步显示, 帮助定位崩溃点
// 用小字体确保 240x135 屏幕能放下多条日志
static void bootLog(const char* tag, const char* msg, bool ok = true) {
    Serial.printf("[BOOT] %s: %s\n", tag, msg);
    // 同步到 TFT (使用 0.5 字号, 行高 9px, middle_left datum 使 y 是行中心)
    static int bootLine = 0;
    if (bootLine < 12) {
        M5Cardputer.Display.setTextSize(0.5);
        M5Cardputer.Display.setTextDatum(middle_left);
        M5Cardputer.Display.setTextColor(ok ? TFT_GREEN : TFT_RED, TFT_BLACK);
        M5Cardputer.Display.drawString(String(ok ? "OK " : "ERR") + String(msg),
                                       4, 16 + bootLine * 9);
        bootLine++;
    }
}

void setup() {
    // 1. 先初始化 USB CDC 串口
    Serial.begin(115200);
    delay(300);
    Serial.println("\n\n========== CardputerADV booting ==========");

    // 2. M5Cardputer 初始化 (含 TFT)
    auto cfg = M5.config();
    M5Cardputer.begin(cfg, true);
    Serial.println("[BOOT] M5Cardputer.begin() done");

    // 准备 TFT 启动日志画面
    M5Cardputer.Display.setRotation(1);
    M5Cardputer.Display.fillScreen(TFT_BLACK);
    M5Cardputer.Display.setTextSize(0.6);
    M5Cardputer.Display.setTextDatum(middle_left);
    M5Cardputer.Display.setTextColor(TFT_YELLOW, TFT_BLACK);
    M5Cardputer.Display.drawString("CardputerADV boot log", 4, 6);
    bootLog("INIT", "M5Cardputer init");

    // 3. 调用 dispatcher.setup (内部已分阶段打日志)
    Serial.println("[BOOT] calling dispatcher.setup()...");
    dispatcher.setup();
    Serial.println("[BOOT] dispatcher.setup() returned");

    bootLog("INIT", "All done");

    // 启动日志短暂显示后清屏进入主菜单
    delay(500);
}

void loop() {
    dispatcher.run();
}
