# WinFrameless

[![Windows](https://github.com/qiuyongjun/FramelessDemo/actions/workflows/windows.yml/badge.svg)](https://github.com/qiuyongjun/FramelessDemo/actions/workflows/windows.yml)

[English](README.en.md) | 中文

Windows 上的 Qt 无边框窗口库。给现有 `QMainWindow`、`QDialog`、`QWidget` 加原生无边框外观，同时保留系统拖动、八向缩放、DWM 阴影、Aero Snap 与 Windows 11 贴靠布局。

零第三方依赖，Qt 5.9+ / Qt 6，MIT。

![三个演示窗口](docs/images/demo-windows.png)

<sub>截图环境：Windows 11 / Qt 6.9.3 / 100% 缩放</sub>

## 接入方式

先选一种方式把库引入工程。新项目推荐 FetchContent；老项目或离线环境可以用 `add_subdirectory`、qmake 或直接复制源码。

> 不想做选择题：新项目用第 1 种方式；窗口代码用 A 写法；没有现成标题栏就用 `TitleBar`。

CMake 接入要求 3.16+；使用仓库里的 `CMakePresets.json` 需要 3.21+。

### 1. CMake FetchContent（推荐）

适合新项目，CMake 会自动拉取并构建依赖：

```cmake
include(FetchContent)
FetchContent_Declare(winframeless
    GIT_REPOSITORY https://github.com/qiuyongjun/FramelessDemo.git
    GIT_TAG v1.3.0)
FetchContent_MakeAvailable(winframeless)

target_link_libraries(MyApp PRIVATE WinFrameless::WinFrameless)
```

### 2. add_subdirectory

适合仓库已经在本地，或作为 git submodule 使用：

```cmake
add_subdirectory(path/to/WinFrameless)
target_link_libraries(MyApp PRIVATE WinFrameless::WinFrameless)
```

作为子目录接入时默认不构建示例与测试，也不注册安装规则；需要时显式打开 `WINFRAMELESS_BUILD_EXAMPLES` / `WINFRAMELESS_BUILD_TESTS` / `WINFRAMELESS_INSTALL`。

### 3. find_package

适合先安装到系统或自定义前缀，再被多个项目共用。在库仓库中执行安装，且必须打开 `WINFRAMELESS_INSTALL`：

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=<Qt 安装目录> -DWINFRAMELESS_INSTALL=ON
cmake --build build
cmake --install build --prefix <安装目录>
```

消费端：

```cmake
find_package(WinFrameless REQUIRED)
target_link_libraries(MyApp PRIVATE WinFrameless::WinFrameless)
```

### 4. qmake

`.pri` 会自动加入源码、头文件搜索路径、系统库和 UTF-8 编译选项：

```qmake
include(path/to/src/winframeless.pri)
```

### 5. 直接复制源码

把 `src/` 下的头文件和 cpp 加入工程，并链接 `dwmapi`、`user32`。

## 窗口代码

先理清两个调用的分工：

| 调用 | 负责 |
|------|------|
| `install(window)` | 去掉系统边框、设置窗口标志、挂接原生消息、处理最大化边距与 DPI；不创建任何 UI |
| `attach(titleBar, maxButton)` | 注册你提供的标题栏控件和最大化按钮；标题栏空白区与 `QLabel` 变成拖动区，按钮变成系统级最大化按钮 |

`ui->titleBar` 不是特殊控件，就是你自己放在窗口里的一个普通 `QWidget`；`ui->btnMax` 是它里面的按钮。库不会替你创建它们，除非你使用自带的 `TitleBar`。

典型结构：

```text
QMainWindow
└─ centralWidget
   └─ QVBoxLayout
      ├─ titleBar（QWidget，通常固定高度 32）
      │  ├─ 图标 / 标题 QLabel
      │  └─ 最小化 / 最大化 / 关闭按钮
      └─ 内容区
```

`titleBar` 和 `btnMax` 都必须是宿主窗口内的控件。`titleBar` 可以放在任意位置，但只有它的空白区和 `QLabel` 会成为拖动区；交互控件保持可点击，自定义装饰控件需要用 `addDragWidget()` 加入。`titleBar` 通常放在顶部；`btnMax` 建议放在 `titleBar` 内，放到内容区虽然也能命中，但那一块会被当成系统标题栏按钮，不建议。

下面两种写法，二选一。

### A. install()（推荐）

在窗口构造函数里、`show()` 之前调用：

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

`install()` 会自动补上 `Qt::FramelessWindowHint`、`Qt::WindowSystemMenuHint`，以及 `QWidget` 派生类缺少的 `Qt::Window`。helper 由窗口持有，不需要额外成员；重复调用返回同一实例。

**调用时机很重要**：`install()` 必须在 `show()` 之前。窗口已经显示时修改窗口标志会销毁并重建原生窗口，所以库会直接返回 `nullptr`，不做任何修改。

### B. 作为成员

helper 必须晚于窗口销毁，声明成成员即可：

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

标题栏中的 `QLabel` 自动支持拖动，按钮保持可点击；原生消息与窗口事件由 helper 接管，不需要覆写 `nativeEvent()` 或 `event()`。

## 标题栏

### 现成标题栏（可选）

不想自己搭标题栏，用自带的 `TitleBar`：

```cpp
#include <winframeless_titlebar.h>

auto *bar = new winframeless::TitleBar(this);
bar->setTitle(QStringLiteral("My App"));
helper->attach(bar);   // helper 来自 install()
```

把它放进窗口顶部布局（`layout->addWidget(bar)`）。图标、标题、最小化/最大化/关闭、悬停反馈都自带；颜色取自 `QPalette`，深色标题栏只需设置调色板。

固定尺寸对话框只保留关闭键：

```cpp
helper->setResizable(false);
bar->setMinimizeButtonVisible(false);
bar->setMaximizeButtonVisible(false);
```

窗口不可最大化（`setResizable(false)` 或关闭 Aero）时，最大化键会自动置灰，不会留下点不动的死键。

### 自定义标题栏

任意 `QWidget` 都可以作为标题栏，但必须是宿主窗口内的控件，否则命中测试不会生效。用两参 `attach()` 显式指定最大化按钮：

```cpp
helper->attach(ui->titleBar, ui->btnMax);
```

- `attach(titleBar)`：标题栏是 `TitleBar` 时自动接管其最大化按钮；普通标题栏保留此前 `setMaximizeButton()` 设置的按钮。
- `attach(titleBar, maxButton)`：显式指定最大化按钮；`nullptr` 会清空。
- 标题栏空白区域和 `QLabel` 可拖；`QAbstractButton`、`QLineEdit`、`QComboBox`、`QTabBar` 等交互控件保持可点击、不参与拖动。
- 纯装饰的自定义控件用 `addDragWidget()` 加入拖动区；不要把交互控件加进去，否则点击会被拖动抢走。
- 最大化按钮位于系统接管的非客户区，Qt 收不到 Enter/Leave；需要悬停视觉时监听 `maximizeButtonHoverChanged`。

完整可运行版本见 [`examples/demo`](examples/demo)。

## 完整最小示例

不需要 `.ui` 文件，一个窗口加一个 `TitleBar` 即可运行：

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
    if (!helper)
        return 1;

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

对应 [`examples/minimal`](examples/minimal)。想先跑示例，构建命令见 [参考文档](docs/reference.md)。

## 构建选项

| 选项 | 默认 | 作用 |
|------|------|------|
| `BUILD_SHARED_LIBS` | `OFF` | `ON` 时构建 DLL，公开头文件自动切换导入/导出声明 |
| `WINFRAMELESS_INSTALL` | 仅顶层工程为 `ON` | 是否注册 `install()` 规则；作为子目录接入时默认关闭 |
| `WINFRAMELESS_BUILD_EXAMPLES` | 仅顶层工程为 `ON` | 构建三个示例 |
| `WINFRAMELESS_BUILD_TESTS` | 仅顶层工程为 `ON` | 构建并注册 ctest 用例 |

## 边界

- 仅支持 **Windows + QWidget**；QML / `QQuickWindow` 不支持
- `install()` 必须在 `show()` 前调用；窗口已显示时返回 `nullptr`
- 标题栏里只有空白区域和 `QLabel` 自动可拖；按钮、输入框等交互控件保持可点击
- 非 Windows 平台可以编译，但没有原生拖动、缩放与阴影
- Qt 5 跨不同缩放率屏幕需要 `PerMonitorV2` 清单

## 文档

- [参考](docs/reference.md)：兼容性、支持矩阵、API、FAQ、构建与测试
- [示例](examples)：minimal、dialog、demo
- [更新日志](CHANGELOG.md) · [贡献指南](CONTRIBUTING.md) · [MIT](LICENSE)
