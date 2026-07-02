#include "SettingsSelection.h"

namespace selections {

SettingsSelection::SettingsSelection(CardputerView& display, CardputerInput& input)
    : display(display), input(input), stringPrompt(display, input) {}

int SettingsSelection::promptInt(const char* title, int defaultVal, int minVal, int maxVal) {
    char prompt[64];
    snprintf(prompt, sizeof(prompt), "%s [%d]", title, defaultVal);
    std::string in = stringPrompt.select(prompt);
    if (in.empty()) return defaultVal;
    int v = atoi(in.c_str());
    if (v < minVal) v = minVal;
    if (v > maxVal) v = maxVal;
    return v;
}

void SettingsSelection::render() {
    M5GFX* d = CardputerView::Display;
    d->fillScreen(BACKGROUND_COLOR);

    // 顶栏 (高度 28, 字号 TEXT_LARGE, middle_center)
    d->fillRect(0, 0, d->width(), 28, RECT_COLOR_DARK);
    d->setTextColor(PRIMARY_COLOR);
    d->setTextSize(TEXT_LARGE);
    d->setTextDatum(middle_center);
    d->drawString("Settings", d->width() / 2, 14);

    // 列表区 (startY=36, rowH=14, 6 行可见, 共 9 项需滚动)
    int startY = 36;
    int rowH   = 14;
    int labelX = 6;
    int valueX = 110;
    int rows   = 9;
    int visibleRows = 6;

    int scrollIdx = focusIdx;
    if (scrollIdx + visibleRows > rows) scrollIdx = rows - visibleRows;
    if (scrollIdx < 0) scrollIdx = 0;

    const char* labels[9];
    char values[9][24];

    labels[0] = "IR Output";
    snprintf(values[0], sizeof(values[0]), "%s",
             globalContext.getIrOutputMode() == 0 ? "Internal" : "External");
    labels[1] = "IR Tx Int";
    snprintf(values[1], sizeof(values[1]), "GPIO%d", globalContext.getIrTxPin());
    labels[2] = "IR Tx Ext";
    snprintf(values[2], sizeof(values[2]), "GPIO%d", globalContext.getIrTxExternalPin());
    labels[3] = "IR Rx";
    snprintf(values[3], sizeof(values[3]), "GPIO%d", globalContext.getIrRxPin());
    labels[4] = "Web Term";
    snprintf(values[4], sizeof(values[4]), "%s", globalContext.getWebEnabled() ? "ON" : "OFF");
    labels[5] = "TCP ModeB";
    snprintf(values[5], sizeof(values[5]), "%s", globalContext.getTcpEnabled() ? "ON" : "OFF");
    labels[6] = "Save SD";
    snprintf(values[6], sizeof(values[6]), "[OK]");
    labels[7] = "Status";
    snprintf(values[7], sizeof(values[7]), "[OK]");
    labels[8] = "Back";
    snprintf(values[8], sizeof(values[8]), "[OK]");

    // 列表项: middle_left datum (setCursor 的 y 是文字垂直中心, x 是左边)
    d->setTextDatum(middle_left);
    d->setTextSize(TEXT_TINY);

    for (int i = 0; i < visibleRows; i++) {
        int rowIdx = scrollIdx + i;
        if (rowIdx >= rows) break;
        int y = startY + i * rowH;

        bool focused = (rowIdx == focusIdx);
        if (focused) {
            d->fillRoundRect(2, y - rowH/2 + 1, d->width() - 4, rowH - 2,
                             DEFAULT_ROUND_RECT, RECT_COLOR_DARK);
            d->drawRoundRect(2, y - rowH/2 + 1, d->width() - 4, rowH - 2,
                             DEFAULT_ROUND_RECT, PRIMARY_COLOR);
            d->setTextColor(PRIMARY_COLOR);
        } else {
            d->setTextColor(TEXT_COLOR);
        }
        d->setCursor(labelX, y);
        d->printf("%s", labels[rowIdx]);
        d->setCursor(valueX, y);
        d->printf("%s", values[rowIdx]);
    }

    // 底栏
    int by = d->height() - 8;
    d->fillRect(0, by - 6, d->width(), 14, RECT_COLOR_DARK);
    d->setTextColor(TEXT_COLOR);
    d->setTextSize(TEXT_TINY);
    d->setTextDatum(middle_left);
    d->setCursor(4, by);
    d->printf("^/v sel  <->toggle  OK=edit");
}

void SettingsSelection::renderStatus() {
    M5GFX* d = CardputerView::Display;
    d->fillScreen(BACKGROUND_COLOR);

    d->fillRect(0, 0, d->width(), 28, RECT_COLOR_DARK);
    d->setTextColor(PRIMARY_COLOR);
    d->setTextSize(TEXT_LARGE);
    d->setTextDatum(middle_center);
    d->drawString("Status", d->width() / 2, 14);

    int y = 38;
    int step = 13;
    d->setTextDatum(middle_left);
    d->setTextSize(TEXT_TINY);

    d->setTextColor(TEXT_COLOR); d->setCursor(6, y); d->printf("SD: %s", globalContext.getSdMounted() ? "Mounted" : "None"); y += step;
    d->setCursor(6, y); d->printf("Tx Int:  GPIO%d", globalContext.getIrTxPin()); y += step;
    d->setCursor(6, y); d->printf("Tx Ext:  GPIO%d", globalContext.getIrTxExternalPin()); y += step;
    d->setCursor(6, y); d->printf("Rx:      GPIO%d", globalContext.getIrRxPin()); y += step;
    d->setCursor(6, y); d->printf("Active:  GPIO%d (%s)",
                                  globalContext.getActiveIrTxPin(),
                                  globalContext.getIrOutputMode() == 0 ? "Int" : "Ext"); y += step;
    d->setCursor(6, y); d->printf("Web: %s  TCP: %s",
                                  globalContext.getWebEnabled() ? "ON" : "OFF",
                                  globalContext.getTcpEnabled() ? "ON" : "OFF"); y += step;

    d->setTextColor(TFT_RED);
    d->setTextDatum(middle_center);
    d->drawString("Press any key to return", d->width() / 2, d->height() - 8);
    while (input.handler() == KEY_NONE) delay(10);
}

void SettingsSelection::select(SdConfigService& configSvc) {
    char key = KEY_NONE;
    bool firstRender = true;

    while (true) {
        if (firstRender || key != KEY_NONE) {
            render();
            firstRender = false;
        }

        key = input.handler();
        if (key == KEY_RETURN) break;

        if (key == KEY_ARROW_DOWN) {
            focusIdx = (focusIdx + 1) % 9;
        } else if (key == KEY_ARROW_UP) {
            focusIdx = (focusIdx == 0) ? 8 : focusIdx - 1;
        } else if (key == KEY_ARROW_LEFT || key == KEY_ARROW_RIGHT) {
            switch (focusIdx) {
                case 0: globalContext.setIrOutputMode(globalContext.getIrOutputMode() == 0 ? 1 : 0); break;
                case 4: globalContext.setWebEnabled(!globalContext.getWebEnabled()); break;
                case 5: globalContext.setTcpEnabled(!globalContext.getTcpEnabled()); break;
            }
        } else if (key == KEY_OK) {
            switch (focusIdx) {
                case 1: {
                    int v = promptInt("IR Tx (Internal) GPIO", globalContext.getIrTxPin(), 0, 48);
                    globalContext.setIrTxPin(v);
                    break;
                }
                case 2: {
                    int v = promptInt("IR Tx (External) GPIO", globalContext.getIrTxExternalPin(), 0, 48);
                    globalContext.setIrTxExternalPin(v);
                    break;
                }
                case 3: {
                    int v = promptInt("IR Rx GPIO", globalContext.getIrRxPin(), 0, 48);
                    globalContext.setIrRxPin(v);
                    break;
                }
                case 6: {
                    configSvc.saveConfig();
                    M5GFX* d = CardputerView::Display;
                    d->fillRect(0, d->height() - 18, d->width(), 16, BACKGROUND_COLOR);
                    d->setTextColor(TFT_GREEN);
                    d->setTextSize(TEXT_TINY);
                    d->setTextDatum(middle_left);
                    d->setCursor(4, d->height() - 10);
                    d->printf("Saved to SD!");
                    delay(800);
                    break;
                }
                case 7: {
                    renderStatus();
                    break;
                }
                case 8: return;
            }
        }
    }
}

} // namespace selections
