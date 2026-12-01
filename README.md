# WinFrameless

[![Windows](https://github.com/qiuyongjun/WinFrameless/actions/workflows/windows.yml/badge.svg)](https://github.com/qiuyongjun/WinFrameless/actions/workflows/windows.yml)

[English](README.en.md) | 中文

Windows 上的 Qt 无边框窗口库：给现有 `QMainWindow`、`QDialog`、`QWidget` 加原生无边框外观，保留系统拖动、八向缩放、DWM 阴影、Aero Snap 与 Windows 11 贴靠布局。零第三方依赖，Qt 5.9+ / Qt 6，MIT。

![三个演示窗口](docs/images/demo-windows.png)

<sub>截图环境：Windows 11 / Qt 6.9.3 / 100% 缩放</sub>

## 快速上手

### 第 1 步：引入库

CMake（FetchContent）：

```cmake
include(FetchContent)
FetchContent_Declare(winframeless
    GIT_REPOSITORY https://github.com/qiuyongjun/WinFrameless.git
    GIT_TAG v1.4.0)
FetchContent_MakeAvailable(winframeless)

target_link_libraries(MyApp PRIVATE WinFrameless::WinFrameless)
```

qmake 只需一行：`include(path/to/src/winframeless.pri)`。其他方式见[参考文档](docs/reference.md#接入方式)。

### 第 2 步：接入窗口

已有标题栏（`.ui` 里的普通 `QWidget` + 按钮）：

```cpp
#include <winframeless.h>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    auto *helper = winframeless::FramelessWindow::install(this);  // 必须在 show() 之前
    ui->setupUi(this);
    if (helper) {
        helper->attach(ui->titleBar, ui->btnMax);
        // 最大化按钮在系统非客户区，点击由库转发为 clicked，这里接系统语义切换
        connect(ui->btnMax, &QAbstractButton::clicked, helper,
                &winframeless::FramelessWindow::toggleMaximized);
    }
}
```

没有标题栏，用自带的 `TitleBar`（最大化/最小化/关闭都已接好）：

```cpp
#include <winframeless_titlebar.h>

auto *helper = winframeless::FramelessWindow::install(this);  // 必须在 show() 之前
if (!helper)
    return;

auto *bar = new winframeless::TitleBar(this);
bar->setTitle(QStringLiteral("My App"));
helper->attach(bar);
layout->insertWidget(0, bar);   // 放进窗口顶部
```

### 第 3 步：运行

不需要其他步骤。完整可运行代码见下方；遇到问题先看[常见问题](docs/reference.md#常见问题)。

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

对应 [`examples/minimal`](examples/minimal)。想先跑示例，构建命令见[参考文档](docs/reference.md#构建与测试)。

## 注意事项

- 仅支持 **Windows + QWidget**；QML / `QQuickWindow` 不支持
- `install()` 必须在 `show()` 前调用；窗口已显示时仅在已正确接入时复用实例，否则返回 `nullptr`
- 非 Windows 平台先用 `isSupported()` 判断，否则会得到无边框但无法拖动的窗口
- 标题栏只有空白区和 `QLabel` 自动可拖；按钮、输入框等交互控件保持可点击

## 更多

- [参考文档](docs/reference.md)：兼容性、接入方式、标题栏、API、FAQ、构建与测试
- [示例](examples)：minimal、dialog、demo
- [更新日志](CHANGELOG.md) · [贡献指南](CONTRIBUTING.md) · [MIT](LICENSE)
