#ifndef SELECTION_MODE_H
#define SELECTION_MODE_H

namespace enums {

// 整合后菜单结构 (扁平扩展8项)
// ─ 内置库 (Ultimate-Remote 原有) ─
//   SCAN           - 扫描匹配遥控器
//   FAVORITES      - 收藏的遥控器
//   FILES          - 从 SD 卡读取 .ir 文件
//   ALL_REMOTES    - 浏览所有内置遥控器
// ─ IRext 整合新增 ─
//   IREXT          - IRext .bin 枚举测试
//   LEARN          - 红外码学习 (捕获/保存/发射/列表)
//   AC_PANEL       - 空调参数面板 (温度/模式/风速/扫风)
//   SETTINGS       - 设置 (引脚配置/IR输出/Web/TCP开关)
enum class SelectionModeEnum {
    SCAN,
    FAVORITES,
    FILES,
    ALL_REMOTES,
    IREXT,
    LEARN,
    AC_PANEL,
    SETTINGS,
    COUNT
};

} // namespace enums

#endif // SELECTION_MODE_H
