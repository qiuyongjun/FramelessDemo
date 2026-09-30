# FramelessDemo
 Qt实现无边框窗口，支持桌面靠边效果

# 开发环境

Qt5.9.9+VS2015（兼容 Qt5/Qt6、MSVC/MinGW）

# 使用方法

1. 将 FramelessBase 文件夹下的 FramelessHelper 代码导入项目，并在 .pro 中链接 `dwmapi`、`user32`。
2. 在需要无边框的窗口类中组合使用 FramelessHelper：
   - 继承对应的 Qt 基类（QMainWindow / QWidget / QDialog）。
   - 持有 `FramelessHelper m_helper;` 成员。
   - 构造里设置 `Qt::FramelessWindowHint`，调用 `m_helper.apply()` 应用原生样式，再 `setTitleBar(...)` 指定标题栏。
   - 重写 `nativeEvent`，一行转发给 `m_helper.nativeEvent(...)`。
   - 按需调用 `setResizable` / `setAeroEnabled` 控制缩放与 DWM 阴影。

