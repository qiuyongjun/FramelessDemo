# 更新日志

本项目遵循 [语义化版本](https://semver.org/lang/zh-CN/)。

## [1.2.0] - 2026-11-30

### 新增

- `TitleBar::setMinimizeButtonVisible()` / `setMaximizeButtonVisible()` / `setCloseButtonVisible()`：
  固定尺寸的对话框可以只保留关闭键
- `TitleBar::setMaximizeEnabled()`：置灰最大化按钮；窗口不可最大化（关闭可缩放或 Aero）时
  由 `FramelessWindow` 自动同步，不再留下点不动的死键
- 三个标题栏按钮补充无障碍名称

### 构建

- 演示程序的 `ui_*.h` 改为 `qt5_wrap_ui` / `qt6_wrap_ui` 显式生成，修复 CMake 4 + Qt5 下
  AUTOUIC 不生成头文件导致的构建失败
- CI 改用 Ninja 单配置生成器；构建失败时把错误行输出为 annotation

## [1.1.0] - 2026-11-30

### 新增

- `winframeless::TitleBar`：开箱可用的标题栏，含图标、标题、最小化/最大化/关闭三键、
  悬停反馈与最大化字形同步；颜色取自 `QPalette`，深色标题栏无需样式表
- `FramelessWindow::install(window)`：自动设置窗口标志并由窗口持有，重复调用幂等
- `WINFRAMELESS_VERSION` / `WINFRAMELESS_VERSION_CHECK(major, minor, patch)` 版本宏
- `titleBar()` / `maximizeButton()` / `resizeBorderWidth()` 读取接口
- `examples/minimal`：两行接入的可运行示例
- 根 `CMakeLists.txt`、`find_package(WinFrameless)` 导出包、ctest 接入

### 变更

- **破坏性**：库更名为 WinFrameless，类改为 `winframeless::FramelessWindow`，
  头文件改为 `winframeless.h`，qmake 入口改为 `src/winframeless.pri`
- `attach(titleBar)` 不再清空已设置的最大化按钮；只有 `attach(titleBar, nullptr)` 才清空
- CMake 优先复用宿主已找到的 Qt，避免 Qt 5 / Qt 6 混链

### 修复

- `install()` 在窗口已显示时 fail-closed，不再改标志导致窗口被隐藏
- 宿主绕过 helper 修改 `contentsMargins` 后，最大化还原不再用旧基线覆盖

## [1.0.0] - 2026-11-30

首个版本：Windows 下的 Qt 无边框窗口库，支持拖动、八向缩放、DWM 阴影、
Aero Snap、Win11 贴靠布局、最大化边距补偿与高 DPI 多屏。
