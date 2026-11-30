# WinFrameless

[![Windows](https://github.com/qiuyongjun/FramelessDemo/actions/workflows/windows.yml/badge.svg)](https://github.com/qiuyongjun/FramelessDemo/actions/workflows/windows.yml)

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
| 编译器 | MSVC 2015+；MinGW 可编译，但未纳入 CI |

非 Windows 平台可以编译，但不会启用无边框增强；用 `winframeless::FramelessWindow::isSupported()` 判断。

CI 覆盖范围：MSVC 2022 + Qt 5.15 / 6.9，包含库、示例、ctest 与 qmake 两条构建路径。Qt 5.9 与 MinGW 是兼容目标，没有持续回归——遇到问题请附上编译器版本提 issue。

## 功能

- **无边框窗口**：保留 DWM 系统阴影与窗口动画
- **现成标题栏**：`TitleBar` 自带图标、标题、最小化/最大化/关闭三键与悬停反馈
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

或者用预设（要求 CMake 3.21+，在 VS 开发者命令行中运行，先把 `QT_ROOT_DIR` 指向 Qt 套件目录）：

```bash
cmake --preset msvc
cmake --build --preset msvc
ctest --preset msvc
```

预设的构建目录是 `build/msvc`，产物也在该目录下，例如 `build/msvc/examples/dialog/WinFramelessDialog.exe`。

手工构建（`cmake -S . -B build`）的产物：`build/src/WinFrameless.lib`、`build/examples/demo/WinFramelessDemo.exe`、`build/examples/minimal/WinFramelessMinimal.exe`、`build/examples/dialog/WinFramelessDialog.exe`、`build/tests/WinFramelessTests.exe`。

qmake 用户：`cd examples/demo && qmake demo.pro && nmake`（MinGW 用 `mingw32-make`），也可以用 Qt Creator 打开 `examples/demo/demo.pro`。

## 接入项目

### CMake

推荐 FetchContent（把地址换成本仓库地址）：

```cmake
include(FetchContent)
FetchContent_Declare(winframeless
    GIT_REPOSITORY https://github.com/qiuyongjun/FramelessDemo.git
    GIT_TAG v1.3.0)
FetchContent_MakeAvailable(winframeless)

target_link_libraries(MyApp PRIVATE WinFrameless::WinFrameless)
```

本仓库就在本地时，`add_subdirectory(path/to/WinFrameless)` 等价；安装后也可以用 `find_package(WinFrameless REQUIRED)` 配合 `WinFrameless::WinFrameless`。安装命令是 `cmake --install build --prefix <安装目录>`，仅当 `WINFRAMELESS_INSTALL` 为 `ON` 时有效。

作为子目录接入时默认不构建示例与测试，也不注册安装规则；需要时显式打开 `WINFRAMELESS_BUILD_EXAMPLES` / `WINFRAMELESS_BUILD_TESTS` / `WINFRAMELESS_INSTALL`。

### 构建选项

| 选项 | 默认 | 作用 |
|------|------|------|
| `BUILD_SHARED_LIBS` | `OFF` | `ON` 时构建 DLL，公开头文件自动切换导入/导出声明 |
| `WINFRAMELESS_INSTALL` | 仅顶层工程为 `ON` | 是否注册 `install()` 规则；作为子目录接入时默认关闭 |
| `WINFRAMELESS_BUILD_EXAMPLES` | 仅顶层工程为 `ON` | 构建三个示例 |
| `WINFRAMELESS_BUILD_TESTS` | 仅顶层工程为 `ON` | 构建并注册 ctest 用例 |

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
    if (helper)   // 窗口已显示时 install() 会拒绝并返回 nullptr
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

### 用现成标题栏（可选）

不想自己搭标题栏就用 `TitleBar`：

```cpp
#include <winframeless_titlebar.h>

auto *bar = new winframeless::TitleBar(this);
bar->setTitle(QStringLiteral("My App"));
helper->attach(bar);   // 自动接管最大化按钮、悬停反馈与 maximizeRequested
```

图标默认取宿主窗口的 `windowIcon()`；外观全部取自 `QPalette`，要做深色标题栏，给 `TitleBar` 设置调色板即可，不需要样式表。标题过长会按宽度省略，最大化/还原字形随窗口状态自动切换。

固定尺寸的对话框通常只需要关闭键：

```cpp
bar->setMinimizeButtonVisible(false);
bar->setMaximizeButtonVisible(false);
```

窗口不可最大化（`setResizable(false)` 或关闭 Aero）时，最大化键会自动置灰，不会留下点不动的死键。完整可运行版本见 [`examples/dialog`](examples/dialog)。

### 完整最小示例

不需要 `.ui` 文件，一个窗口加一个 `TitleBar` 即可运行，对应 [`examples/minimal`](examples/minimal)：

```cpp
#include <winframeless.h>
#include <winframeless_titlebar.h>

#include <QApplication>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QWidget window;
    auto *helper = winframeless::FramelessWindow::install(&window);

    auto *titleBar = new winframeless::TitleBar(&window);
    titleBar->setTitle(QStringLiteral("Hello Frameless"));
    helper->attach(titleBar);

    auto *content = new QLabel(QStringLiteral("Drag the title bar, resize from any edge."));
    content->setAlignment(Qt::AlignCenter);

    auto *layout = new QVBoxLayout(&window);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(titleBar);
    layout->addWidget(content, 1);

    window.resize(520, 320);
    window.show();
    return app.exec();
}
```

要自己搭标题栏也可以：任意 `QWidget` 都行，里面的 `QLabel` 自动可拖，按钮保持可点击。

## API 一览

| 接口 | 作用 |
|------|------|
| `install(window)` | 设好窗口标志并返回由窗口持有的实例，重复调用幂等；窗口已显示时返回 `nullptr` |
| `TitleBar` | 现成标题栏：图标、标题、三键、悬停与最大化字形，接 `attach()` 即用 |
| `TitleBar` 按钮 | `setMinimizeButtonVisible` / `setMaximizeButtonVisible` / `setCloseButtonVisible` / `setMaximizeEnabled` |
| `attach(titleBar)` | 绑定标题栏；标题栏是 `TitleBar` 时自动接管其最大化按钮，普通标题栏保留已设按钮 |
| `attach(titleBar, maxButton)` | 显式指定最大化按钮；`maxButton` 传 `nullptr` 才会清空 |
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

- [自动化测试](tests/)：Windows 上以 Qt 5.15 与 Qt 6.9 分别构建运行，覆盖命中码、悬停信号、最大化/还原、`install()` 生命周期、`TitleBar` 自动接线；CI 同时构建 demo、minimal、dialog 与 qmake 工程
- 示例：[minimal](examples/minimal)（两行接入）、[dialog](examples/dialog)（固定尺寸对话框）、[demo](examples/demo)（手工标题栏与运行时开关）
- [手工回归清单](docs/regression-checklist.md)
- [更新日志](CHANGELOG.md) · [贡献指南](CONTRIBUTING.md)
- 许可证：[MIT](LICENSE)
