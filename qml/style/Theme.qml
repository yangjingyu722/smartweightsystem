import QtQuick 2.12

QtObject {
    // 当前是否暗色模式
    property bool darkMode: true

    // 主色调 (两种模式共用)
    readonly property color primaryColor: "#00E5FF"
    readonly property color primaryDim: "#00B8D4"
    readonly property color accentColor: "#FF6D00"

    // 背景色
    readonly property color bgMain:        darkMode ? "#0F172A" : "#F1F5F9"
    readonly property color panelBg:       darkMode ? "#1E293B" : "#FFFFFF"
    readonly property color sidebarBg:     darkMode ? "#0B1120" : "#FFFFFF"
    readonly property color inputBg:       darkMode ? "#0F172A" : "#F8FAFC"
    readonly property color hoverBg:       darkMode ? "#1E293B" : "#E2E8F0"
    readonly property color codeBg:        darkMode ? "#000000" : "#F8FAFC"

    // 文字色
    readonly property color textMain:      darkMode ? "#F8FAFC" : "#1E293B"
    readonly property color textSub:       darkMode ? "#94A3B8" : "#64748B"
    readonly property color textMuted:     darkMode ? "#64748B" : "#94A3B8"

    // 状态色
    readonly property color successColor:  "#10B981"
    readonly property color warningColor:  "#F59E0B"
    readonly property color dangerColor:   "#EF4444"
    readonly property color infoColor:     "#3B82F6"

    // 状态背景
    readonly property color successBg:     darkMode ? "#064E3B" : "#D1FAE5"
    readonly property color warningBg:     darkMode ? "#422006" : "#FEF3C7"
    readonly property color dangerBg:      darkMode ? "#7F1D1D" : "#FEE2E2"
    readonly property color infoBg:        darkMode ? "#1E3A5F" : "#DBEAFE"

    // 边框
    readonly property color borderColor:   darkMode ? "#334155" : "#E2E8F0"
    readonly property color borderLight:   darkMode ? "#475569" : "#CBD5E1"

    // 按钮
    readonly property color btnPrimary:    "#00E5FF"
    readonly property color btnPrimaryText:darkMode ? "#0F172A" : "#0F172A"
    readonly property color btnSecondary:  darkMode ? "#475569" : "#E2E8F0"
    readonly property color btnSecondaryText: darkMode ? "#F8FAFC" : "#475569"

    // 图表
    readonly property color chartBar:      darkMode ? "#00E5FF" : "#0284C7"
    readonly property color chartLine:     "#10B981"
    readonly property color chartFill:     darkMode ? "#10B98130" : "#10B98120"

    // 卡片阴影（用于弹窗等）
    readonly property color shadowColor:   darkMode ? "#00000080" : "#00000020"
}
