#include "IRLearnSelection.h"

namespace selections {

IRLearnSelection::IRLearnSelection(CardputerView& display, CardputerInput& input)
    : display(display), input(input), stringPrompt(display, input) {}

void IRLearnSelection::select(IRLearnService& learn) {
    int selIdx = 0;
    int scrollIdx = 0;
    char key = KEY_NONE;
    bool firstRender = true;
    Phase phase = MENU;

    while (true) {
        // 学习模式轮询
        if (learn.isLearning()) {
            learn.pollReceiver();
            if (learn.isCaptured()) {
                phase = CAPTURED;
                firstRender = true;
            } else if (!learn.isLearning()) {
                phase = MENU;
                firstRender = true;
            }
        }

        if (phase == MENU) {
            if (firstRender || key != KEY_NONE) {
                renderMenu(learn, scrollIdx, selIdx);
                firstRender = false;
            }
            key = input.handler();
            if (key == KEY_RETURN) break;

            int total = 1 + learn.getCount();
            const int rowsPerScreen = 5;

            if (key == KEY_ARROW_DOWN) {
                selIdx = (selIdx + 1) % total;
                if (selIdx >= scrollIdx + rowsPerScreen) scrollIdx = selIdx - rowsPerScreen + 1;
                if (selIdx < scrollIdx) scrollIdx = selIdx;
            } else if (key == KEY_ARROW_UP) {
                selIdx = (selIdx == 0) ? total - 1 : selIdx - 1;
                if (selIdx < scrollIdx) scrollIdx = selIdx;
                if (selIdx >= scrollIdx + rowsPerScreen) scrollIdx = selIdx - rowsPerScreen + 1;
            } else if (key == KEY_OK) {
                if (selIdx == 0) {
                    learn.startLearn();
                    phase = LEARNING;
                    firstRender = true;
                } else {
                    auto& list = learn.getList();
                    int idx = selIdx - 1;
                    if (idx >= 0 && idx < (int)list.size()) {
                        learn.play(list[idx].id);
                    }
                }
            } else if (key == KEY_FAVORITE) {
                if (selIdx > 0) {
                    auto& list = learn.getList();
                    int idx = selIdx - 1;
                    if (idx >= 0 && idx < (int)list.size()) {
                        learn.remove(list[idx].id);
                        if (selIdx >= 1 + learn.getCount()) selIdx = std::max(0, selIdx - 1);
                    }
                }
            } else if (key == 'l' || key == 'L') {
                learn.startLearn();
                phase = LEARNING;
                firstRender = true;
            }
        } else if (phase == LEARNING) {
            if (firstRender || learn.isCaptured() || !learn.isLearning()) {
                if (learn.isCaptured()) {
                    phase = CAPTURED;
                    firstRender = true;
                } else if (!learn.isLearning()) {
                    phase = MENU;
                    firstRender = true;
                } else {
                    renderLearning(learn, 30);
                    firstRender = false;
                }
            }
            key = input.handler();
            if (key == KEY_RETURN || key == KEY_DEL) {
                learn.stopLearn();
                phase = MENU;
                firstRender = true;
            }
        } else if (phase == CAPTURED) {
            if (firstRender) {
                renderCaptured(learn);
                firstRender = false;
            }
            // 简化名称输入: 用 StringPromptSelection
            std::string name = stringPrompt.select("Enter name (OK=save, <-=cancel)");
            if (!name.empty()) {
                learn.save(name);
            } else {
                learn.cancelLearn();
                learn.stopLearn();
            }
            phase = MENU;
            firstRender = true;
        }
    }
}

void IRLearnSelection::renderMenu(IRLearnService& learn, int scrollIdx, int selIdx) {
    M5GFX* d = CardputerView::Display;
    d->fillScreen(BACKGROUND_COLOR);

    // 顶栏
    d->fillRect(0, 0, d->width(), 28, RECT_COLOR_DARK);
    d->setTextColor(PRIMARY_COLOR);
    d->setTextSize(TEXT_LARGE);
    d->setTextDatum(middle_center);
    char title[32];
    snprintf(title, sizeof(title), "IR Learn  [%d]", learn.getCount());
    d->drawString(title, d->width() / 2, 14);

    // 列表区 (startY=38, rowH=17, 5 行可见)
    int startY = 38;
    int rowH = 17;
    const int rowsPerScreen = 5;

    d->setTextSize(TEXT_TINY);

    // 项 0: Start Learn
    int row0Y = startY;
    bool focused = (selIdx == 0);
    if (focused) {
        d->fillRoundRect(2, row0Y - rowH/2 + 1, d->width() - 4, rowH - 2,
                         DEFAULT_ROUND_RECT, RECT_COLOR_DARK);
        d->drawRoundRect(2, row0Y - rowH/2 + 1, d->width() - 4, rowH - 2,
                         DEFAULT_ROUND_RECT, PRIMARY_COLOR);
        d->setTextColor(PRIMARY_COLOR);
    } else {
        d->setTextColor(TFT_GREEN);
    }
    d->setCursor(6, row0Y);
    d->printf("> Start Learn (L)");

    // 已学码列表
    auto& list = learn.getList();
    for (int i = 1; i < rowsPerScreen && scrollIdx + i < (int)list.size() + 1; i++) {
        int idx = scrollIdx + i;
        if (idx == 0) continue;
        int listIdx = idx - 1;
        if (listIdx >= (int)list.size()) break;

        int y = startY + i * rowH;
        focused = (idx == selIdx);
        if (focused) {
            d->fillRoundRect(2, y - rowH/2 + 1, d->width() - 4, rowH - 2,
                             DEFAULT_ROUND_RECT, RECT_COLOR_DARK);
            d->drawRoundRect(2, y - rowH/2 + 1, d->width() - 4, rowH - 2,
                             DEFAULT_ROUND_RECT, PRIMARY_COLOR);
            d->setTextColor(PRIMARY_COLOR);
        } else {
            d->setTextColor(TEXT_COLOR);
        }
        d->setCursor(6, y);
        char buf[40];
        snprintf(buf, sizeof(buf), "#%d %s", list[listIdx].id, list[listIdx].name.c_str());
        d->printf("%.34s", buf);
    }

    // 底栏
    int by = d->height() - 12;
    d->fillRect(0, by - 2, d->width(), 14, RECT_COLOR_DARK);
    d->setTextColor(TEXT_COLOR);
    d->setTextSize(TEXT_TINY);
    d->setCursor(4, by + 4);
    d->printf("OK=play SP=del L=learn <-=exit");
}

void IRLearnSelection::renderLearning(IRLearnService& learn, int remainSec) {
    M5GFX* d = CardputerView::Display;
    d->fillScreen(BACKGROUND_COLOR);

    d->setTextColor(TFT_YELLOW);
    d->setTextSize(TEXT_LARGE);
    d->setTextDatum(middle_center);
    d->drawString("LEARNING...", d->width() / 2, 40);

    d->setTextSize(2.0);
    d->setTextColor(TFT_WHITE);
    char secStr[8];
    snprintf(secStr, sizeof(secStr), "%ds", remainSec);
    d->drawString(secStr, d->width() / 2, 75);

    d->setTextSize(TEXT_TINY);
    d->setTextColor(TFT_GREEN);
    d->setCursor(8, 100);
    d->printf("Point remote at IR receiver");
    d->setCursor(8, 112);
    d->printf("GPIO%d", globalContext.getIrRxPin());

    d->setTextColor(TFT_RED);
    d->setTextDatum(middle_center);
    d->drawString("<-/DEL to cancel", d->width() / 2, d->height() - 8);
}

void IRLearnSelection::renderCaptured(IRLearnService& learn) {
    M5GFX* d = CardputerView::Display;
    d->fillScreen(BACKGROUND_COLOR);

    d->setTextColor(TFT_GREEN);
    d->setTextSize(TEXT_LARGE);
    d->setTextDatum(middle_center);
    d->drawString("CAPTURED!", d->width() / 2, 40);

    d->setTextSize(TEXT_TINY);
    d->setTextColor(TFT_WHITE);
    d->setCursor(8, 70);
    d->printf("Pulses: %d", (int)learn.getLastCaptured().size());

    d->setTextColor(TFT_YELLOW);
    d->setCursor(8, 90);
    d->printf("Enter name in prompt...");
}

} // namespace selections
