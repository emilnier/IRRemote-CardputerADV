#include "AcPanelSelection.h"

namespace selections {

AcPanelSelection::AcPanelSelection(CardputerView& display, CardputerInput& input)
    : display(display), input(input) {}

const char* AcPanelSelection::modeName(int m) {
    static const char* names[] = {"COOL","HEAT","AUTO","FAN","DRY"};
    return (m >= 0 && m <= 4) ? names[m] : "?";
}

const char* AcPanelSelection::fanName(int f) {
    static const char* names[] = {"AUTO","LOW","MED","HIGH"};
    return (f >= 0 && f <= 3) ? names[f] : "?";
}

void AcPanelSelection::render(IRextService& irext) {
    auto& ac = irext.getAcStatus();
    M5GFX* d = CardputerView::Display;
    d->fillScreen(BACKGROUND_COLOR);

    // 顶栏
    d->fillRect(0, 0, d->width(), 28, RECT_COLOR_DARK);
    d->setTextColor(PRIMARY_COLOR);
    d->setTextSize(TEXT_LARGE);
    d->setTextDatum(middle_center);
    char title[32];
    snprintf(title, sizeof(title), "AC Panel  %s", ac.power == 0 ? "[ON]" : "[OFF]");
    d->drawString(title, d->width() / 2, 14);

    // 温度大字 (中央上方)
    d->setTextColor(ac.power == 0 ? TFT_WHITE : 0x7BEF);
    d->setTextSize(2.5);
    d->setTextDatum(middle_center);
    char tempStr[8];
    snprintf(tempStr, sizeof(tempStr), "%dC", ac.temp);
    d->drawString(tempStr, d->width() / 2, 50);

    // 6 项参数行 (startY=78, rowH=10)
    int startY = 78;
    int rowH = 10;
    int labelX = 8;
    int valueX = 130;

    const char* labels[] = {"Mode","Fan","Swing","Power","Send"};
    char values[5][16];
    snprintf(values[0], sizeof(values[0]), "%s", modeName(ac.mode));
    snprintf(values[1], sizeof(values[1]), "%s", fanName(ac.fan));
    snprintf(values[2], sizeof(values[2]), "%s", ac.swing == 0 ? "SWING" : "FIXED");
    snprintf(values[3], sizeof(values[3]), "%s", ac.power == 0 ? "ON" : "OFF");
    snprintf(values[4], sizeof(values[4]), "[OK]");

    d->setTextSize(TEXT_TINY);
    for (int i = 0; i < 5; i++) {
        int y = startY + i * rowH;
        bool focused = (i == focusItem);
        if (focused) {
            d->fillRoundRect(2, y - rowH/2 + 1, d->width() - 4, rowH - 1,
                             DEFAULT_ROUND_RECT, RECT_COLOR_DARK);
            d->drawRoundRect(2, y - rowH/2 + 1, d->width() - 4, rowH - 1,
                             DEFAULT_ROUND_RECT, PRIMARY_COLOR);
            d->setTextColor(PRIMARY_COLOR);
        } else {
            d->setTextColor(TEXT_COLOR);
        }
        d->setCursor(labelX, y);
        d->printf("%-7s", labels[i]);
        d->setCursor(valueX, y);
        d->printf("%s", values[i]);
    }

    // 底栏提示
    int by = d->height() - 12;
    d->fillRect(0, by - 2, d->width(), 14, RECT_COLOR_DARK);
    d->setTextColor(TEXT_COLOR);
    d->setTextSize(TEXT_TINY);
    d->setCursor(4, by + 4);
    d->printf("<->sel ^v adj OK=send <-=exit");
}

void AcPanelSelection::select(IRextService& irext) {
    if (irext.getBinList().empty()) {
        irext.loadBinList();
    }
    if (irext.getBinList().empty()) {
        M5GFX* d = CardputerView::Display;
        d->fillScreen(BACKGROUND_COLOR);
        d->setTextColor(TFT_RED);
        d->setTextSize(TEXT_LARGE);
        d->setTextDatum(middle_center);
        d->drawString("No .bin loaded", d->width() / 2, 40);
        d->setTextColor(TEXT_COLOR);
        d->setTextSize(TEXT_TINY);
        d->drawString("AC Panel needs IRext .bin", d->width() / 2, 65);
        d->drawString("Use IREXT menu first", d->width() / 2, 80);
        d->setTextColor(PRIMARY_COLOR);
        d->drawString("Press any key to return", d->width() / 2, d->height() - 12);
        while (input.handler() == KEY_NONE) delay(10);
        return;
    }

    char key = KEY_NONE;
    bool firstRender = true;

    while (true) {
        if (firstRender || key != KEY_NONE) {
            render(irext);
            firstRender = false;
        }

        key = input.handler();
        if (key == KEY_RETURN) break;

        auto& ac = irext.getAcStatus();

        if (key == KEY_ARROW_RIGHT) {
            focusItem = (focusItem + 1) % 5;
        } else if (key == KEY_ARROW_LEFT) {
            focusItem = (focusItem == 0) ? 4 : focusItem - 1;
        } else if (key == KEY_ARROW_UP || key == KEY_ARROW_DOWN) {
            int dir = (key == KEY_ARROW_UP) ? +1 : -1;
            switch (focusItem) {
                case 0: {
                    int m = ac.mode + dir;
                    if (m < 0) m = 4; if (m > 4) m = 0;
                    irext.setAcMode(m);
                    break;
                }
                case 1: {
                    int f = ac.fan + dir;
                    if (f < 0) f = 3; if (f > 3) f = 0;
                    irext.setAcFan(f);
                    break;
                }
                case 2:
                    irext.setAcSwing(ac.swing == 0 ? 1 : 0);
                    break;
                case 3:
                    irext.setAcPower(ac.power == 0 ? 1 : 0);
                    break;
                case 4:
                    break;
            }
        } else if (key == KEY_OK) {
            if (focusItem == 4) {
                ac.funcCode = 0;
                irext.sendCurrent();
            } else if (focusItem == 0) {
                irext.setAcMode(ac.mode);
            } else if (focusItem == 1) {
                irext.setAcFan(ac.fan);
            } else if (focusItem == 2) {
                irext.setAcSwing(ac.swing);
            } else if (focusItem == 3) {
                irext.setAcPower(ac.power);
            }
        } else if (key == '+' || key == '=') {
            irext.setAcTemperature(ac.temp + 1);
        } else if (key == '-') {
            irext.setAcTemperature(ac.temp - 1);
        } else if (key == 'p' || key == 'P') {
            irext.setAcPower(ac.power == 0 ? 1 : 0);
        }
    }
}

} // namespace selections
