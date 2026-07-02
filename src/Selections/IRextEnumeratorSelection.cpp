#include "IRextEnumeratorSelection.h"

namespace selections {

IRextEnumeratorSelection::IRextEnumeratorSelection(CardputerView& display, CardputerInput& input)
    : display(display), input(input) {}

void IRextEnumeratorSelection::select(IRextService& irext) {
    // 首次进入自动加载 bin 列表
    if (irext.getBinList().empty()) {
        irext.loadBinList();
    }

    auto& bins = irext.getBinList();
    if (bins.empty()) {
        M5GFX* d = CardputerView::Display;
        d->fillScreen(BACKGROUND_COLOR);
        d->setTextColor(TFT_RED);
        d->setTextSize(TEXT_LARGE);
        d->setTextDatum(middle_center);
        d->drawString("No .bin files", d->width() / 2, 40);

        d->setTextColor(TEXT_COLOR);
        d->setTextSize(TEXT_TINY);
        d->setCursor(8, 70);
        d->printf("Put .bin files in SD card:");
        d->setTextColor(TFT_GREEN);
        d->setCursor(8, 84);
        d->printf("/IRRemote/irext_bins/");
        d->setTextColor(TEXT_COLOR);
        d->setCursor(8, 98);
        d->printf("Use upload_bins.py prepare");

        d->setTextColor(PRIMARY_COLOR);
        d->setTextDatum(middle_center);
        d->drawString("Press any key to return", d->width() / 2, d->height() - 12);
        while (input.handler() == KEY_NONE) delay(10);
        return;
    }

    char key = KEY_NONE;
    uint16_t scrollIdx = 0;
    bool firstRender = true;
    const int rowsPerScreen = 5;

    while (true) {
        if (firstRender || key != KEY_NONE) {
            renderList(irext, scrollIdx);
            firstRender = false;
        }

        key = input.handler();
        if (key == KEY_RETURN) break;

        if (key == KEY_ARROW_DOWN) {
            scrollIdx = (scrollIdx + 1) % bins.size();
        } else if (key == KEY_ARROW_UP) {
            scrollIdx = (scrollIdx == 0) ? bins.size() - 1 : scrollIdx - 1;
        } else if (key == KEY_OK) {
            if (irext.getEnumState() == IRExtEnumState::IDLE) {
                irext.enumGoto(scrollIdx + 1);
            } else {
                irext.enumNext();
            }
            scrollIdx = irext.getEnumIndex();
            renderList(irext, scrollIdx);
        } else if (key == KEY_FAVORITE) {
            irext.enumGoto(scrollIdx + 1);
            irext.enumMarkHit();
            irext.enumNext();
            scrollIdx = irext.getEnumIndex();
            renderList(irext, scrollIdx);
        } else if (key == 'r' || key == 'R') {
            irext.enumResend();
        } else if (key == 's' || key == 'S') {
            irext.enumSkip();
            scrollIdx = irext.getEnumIndex();
            renderList(irext, scrollIdx);
        } else if (key == 'g' || key == 'G') {
            irext.enumGoto(1);
            scrollIdx = 0;
            renderList(irext, scrollIdx);
        }
    }
}

void IRextEnumeratorSelection::renderList(IRextService& irext, uint16_t scrollIdx) {
    auto& bins = irext.getBinList();
    auto& hits = irext.getHits();
    int curIdx = irext.getEnumIndex();

    M5GFX* d = CardputerView::Display;
    d->fillScreen(BACKGROUND_COLOR);

    // 顶栏 (高度 28, 与原项目一致)
    d->fillRect(0, 0, d->width(), 28, RECT_COLOR_DARK);
    d->setTextColor(PRIMARY_COLOR);
    d->setTextSize(TEXT_LARGE);
    d->setTextDatum(middle_center);
    char title[48];
    snprintf(title, sizeof(title), "IREXT  [%d/%d]", curIdx + 1, (int)bins.size());
    d->drawString(title, d->width() / 2, 14);

    // 列表区 (startY=32, 每行 17, 5 行)
    int startY = 38;
    int rowH = 17;
    int rowsPerScreen = 5;

    d->setTextSize(TEXT_TINY);

    for (int i = 0; i < rowsPerScreen && scrollIdx + i < (int)bins.size(); i++) {
        int idx = scrollIdx + i;
        bool selected = (idx == scrollIdx);
        bool current  = (idx == curIdx);
        bool hit      = (std::find(hits.begin(), hits.end(), idx) != hits.end());

        int y = startY + i * rowH;

        // 选中底纹
        if (selected) {
            d->fillRoundRect(2, y - rowH/2 + 1, d->width() - 4, rowH - 2,
                             DEFAULT_ROUND_RECT, RECT_COLOR_DARK);
            d->drawRoundRect(2, y - rowH/2 + 1, d->width() - 4, rowH - 2,
                             DEFAULT_ROUND_RECT, PRIMARY_COLOR);
        }

        // 颜色 + 标记
        uint16_t color = TEXT_COLOR;
        const char* mark = "  ";
        if (current) { color = TFT_CYAN; mark = "> "; }
        if (hit)     { color = TFT_YELLOW; mark = "* "; }
        if (current && hit) { mark = "*>"; }
        d->setTextColor(color);

        // 截断文件名 (TEXT_TINY 0.45, 240px 宽约可放 36 字符)
        char buf[40];
        snprintf(buf, sizeof(buf), "%.34s", bins[idx].name.c_str());
        d->setCursor(6, y);
        d->printf("%s%s", mark, buf);
    }

    // 底栏 (高度 14)
    int by = d->height() - 12;
    d->fillRect(0, by - 2, d->width(), 14, RECT_COLOR_DARK);
    d->setTextColor(TEXT_COLOR);
    d->setTextSize(TEXT_TINY);
    d->setCursor(4, by + 4);

    const char* stateStr = "?";
    switch (irext.getEnumState()) {
        case IRExtEnumState::IDLE:    stateStr = "IDLE"; break;
        case IRExtEnumState::RUNNING: stateStr = "RUN"; break;
        case IRExtEnumState::PAUSED:  stateStr = "PAUSE"; break;
        case IRExtEnumState::DONE:    stateStr = "DONE"; break;
    }
    d->printf("%s hit:%d  OK=next SP=hit", stateStr, (int)irext.getHits().size());
}

} // namespace selections
