#ifndef IREXT_ENUMERATOR_SELECTION_H
#define IREXT_ENUMERATOR_SELECTION_H

#include <Views/CardputerView.h>
#include <Inputs/CardputerInput.h>
#include <Contexts/GlobalContext.h>
#include <Services/IRextService.h>

using namespace views;
using namespace inputs;
using namespace contexts;
using namespace services;

namespace selections {

// IRextEnumeratorSelection — Cardputer TFT 上的 IRext 枚举界面
// 操作:
//   ↑↓      翻 bin 列表
//   OK      发射当前 + 下一条
//   SPACE   标记命中 + 下一条
//   ←(返回) 退出
//   'r'     重发当前
//   's'     跳过
class IRextEnumeratorSelection {
public:
    IRextEnumeratorSelection(CardputerView& display, CardputerInput& input);

    // 进入枚举界面, 返回时表示退出
    void select(IRextService& irext);

private:
    CardputerView& display;
    CardputerInput& input;
    GlobalContext& globalContext = GlobalContext::getInstance();

    void renderList(IRextService& irext, uint16_t scrollIdx);
    void renderStatus(IRextService& irext);
};

} // namespace selections

#endif // IREXT_ENUMERATOR_SELECTION_H
