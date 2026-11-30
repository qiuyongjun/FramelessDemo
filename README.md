# WinFrameless

[English](README.en.md) | 中文

Windows 上的 Qt 无边框窗口库。零第三方依赖，给现有 `QMainWindow`、`QDialog`、`QWidget` 加上原生质感的无边框外观，同时保留系统拖动、八向缩放、DWM 阴影、Aero Snap 与 Windows 11 贴靠布局。

![三个演示窗口](docs/images/demo-windows.png)

<sub>截图环境：Windows 11 / Qt 6.9.3 / 100% 缩放</sub>

## 兼容性

| 项目 | 范围 |
|------|------|
| 平台 | Windows 10/11；Qt 5 构建可低至 Windows 7 |
| Qt | Qt 5.9+ / Qt 6，C++11 起 |
| 窗口 | `QWidget` 体系（`QMainWindow` / `QDialog` / `QWidget`）；**不支持 QML** |
| 编译器 | MSVC 2015+ / MinGW |

非 Windows 平台可以编译，但不会启用无边框增强；用 `winframeless::FramelessWindow::isSupported()` 判断。

## 功能

- **无边框窗口**：保留 DWM 系统阴影与窗口动画
- **拖动与最大化**：拖动标题栏移动，双击或点击按钮最大化，支持 Win11 Snap Layouts
- **八方向缩放**：窗口四边与四角均可拖拽调整大小
- **最大化边距补偿**：最大化时内容不被裁切
- **高 DPI 适配**：不同缩放率的显示器之间移动、最大化时表现正确
- **Aero Snap**：拖到屏幕边缘分屏、`Win + 方向键` 贴靠均可用
- **零第三方依赖**：只需 Qt 与 Windows 系统库

## 快速开始

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=<Qt 安装目录>
cmake --build build
ctest --test-dir build -C Release
```

产物：`build/src/WinFrameless.lib`、`build/examples/demo/WinFramelessDemo.exe`、`build/tests/WinFramelessTests.exe`。

qmake 用户：`cd examples/demo && qmake demo.pro && nmake`（MinGW 用 `mingw32-make`），也可以用 Qt Creator 打开 `examples/demo/demo.pro`。

## 接入项目

### CMake

推荐 FetchContent（把地址换成本仓库地址）：

```cmake
include(FetchContent)
FetchContent_Declare(winframeless
    GIT_REPOSITORY <your-repo-url>
    GIT_TAG v1.0.0)
FetchContent_MakeAvailable(winframeless)

target_link_libraries(MyApp PRIVATE WinFrameless::WinFrameless)
```

本仓库就在本地时，`add_subdirectory(path/to/WinFrameless)` 等价；安装后也可以用 `find_package(WinFrameless REQUIRED)` 配合 `WinFrameless::WinFrameless`。

作为子目录接入时默认不构建示例与测试，需要时显式打开 `WINFRAMELESS_BUILD_EXAMPLES` / `WINFRAMELESS_BUILD_TESTS`。

### qmake

```qmake
include(path/to/src/winframeless.pri)
```

## 窗口代码

两种写法，二选一。

### A. `install()`（推荐）

在构造函数里、`show()` 之前调用：

```cpp
#include <winframeless.h>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    auto *helper = winframeless::FramelessWindow::install(this);
    ui->setupUi(this);
    helper->attach(ui->titleBar, ui->btnMax);
}
```

`install()` 会自动补上 `Qt::FramelessWindowHint`、`Qt::WindowSystemMenuHint`，以及 `QWidget` 派生类缺少的 `Qt::Window`；helper 由窗口持有，不需要额外的成员声明，重复调用返回同一实例。

### B. 作为成员

helper 必须晚于窗口销毁，声明成成员即可满足：

```cpp
class MainWindow : public QMainWindow
{
    // ...
private:
    winframeless::FramelessWindow m_helper;
};

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), m_helper(this)
{
    // 标志必须在原生窗口创建前设置
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint | Qt::WindowSystemMenuHint);

    ui->setupUi(this);
    m_helper.attach(ui->titleBar, ui->btnMax);
}
```

标题栏中的文字（`QLabel`）自动支持拖动，按钮保持可点击，无需额外配置。原生消息与窗口事件由 helper 自动接管，不需要覆写 `nativeEvent()` 或 `event()`。

### 完整最小示例

不需要 `.ui` 文件，一个窗口、一个标题栏即可运行：

```cpp
#include <winframeless.h>

#include <QApplication>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>

class HelloWindow : public QWidget
{
public:
    HelloWindow()
    {
        auto *helper = winframeless::FramelessWindow::install(this);

        // 最简单的标题栏：整块 QLabel 自动成为拖动区
        auto *titleBar = new QLabel("Hello Frameless", this);
        titleBar->setFixedHeight(32);
        titleBar->setStyleSheet("background:#3a3a3a; color:white; padding-left:10px;");

        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(titleBar);
        layout->addStretch();

        helper->attach(titleBar);
    }
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    HelloWindow window;
    window.resize(480, 320);
    window.show();
    return app.exec();
}
```

标题栏换成含按钮的 `QWidget` 时，按钮同样无需额外处理，保持可点击。

## API 一览

| 接口 | 作用 |
|------|------|
| `install(window)` | 设好窗口标志并返回由窗口持有的实例，重复调用幂等 |
| `attach(titleBar, maxButton)` | 一次绑定标题栏与最大化按钮；`maxButton` 传 `nullptr` 会清空已设置的按钮 |
| `setResizable(bool)` | 是否允许缩放；关闭后同时失去最大化语义 |
| `setAeroEnabled(bool)` | 系统阴影与最大化语义的总开关 |
| `setResizeBorderWidth(int)` | 边缘命中区宽度，逻辑像素，默认 4 |
| `toggleMaximized()` | 走系统语义切换最大化/还原 |
| `isSupported()` | 当前平台是否启用增强 |
| `maximizeButtonHoverChanged(bool)` | 最大化按钮悬停变化（该区域归系统，需自绘） |
| `WINFRAMELESS_VERSION` | 编译期版本号，与 `WINFRAMELESS_VERSION_CHECK(major, minor, patch)` 比较 |

## 常见问题

**最大化按钮没有悬停高亮？** 该区域由系统接管；监听 `maximizeButtonHoverChanged` 信号即可自绘悬停效果。

**最大化后边缘露出约 8px 背景？** 把顶层窗口背景色设为与标题栏一致即可。

**没有阴影或无法最大化？** 可能关闭了 Aero 阴影，或系统未开启 DWM 合成。

**标题栏拖不动？** 依次确认：`attach()` 在 `setupUi()` 之后调用；标题栏是宿主窗口内的控件；标题栏上放的不是按钮等交互控件（需要时用 `addDragWidget()` 显式加入）。

**能用于 QML 吗？** 目前仅支持 QWidget，不支持 `QQuickWindow`。

**其他平台可以用吗？** 可以编译，但只有 Windows 会启用无边框增强。

**Qt 5 跨屏 DPI 不生效？** 需要在可执行文件中嵌入 `PerMonitorV2` 清单。

## 更多

- [自动化测试](tests/)：Windows 上以 Qt 5.15 与 Qt 6.9 分别构建运行，覆盖命中码、悬停信号、最大化/还原、`install()` 生命周期；CI 同时构建 demo 与 qmake 工程
- [手工回归清单](docs/regression-checklist.md)
- 许可证：[MIT](LICENSE)
