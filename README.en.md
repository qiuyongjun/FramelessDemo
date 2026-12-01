# WinFrameless

[![Windows](https://github.com/qiuyongjun/WinFrameless/actions/workflows/windows.yml/badge.svg)](https://github.com/qiuyongjun/WinFrameless/actions/workflows/windows.yml)

English | [中文](README.md)

A frameless-window library for Qt on Windows: it gives existing `QMainWindow`, `QDialog` and `QWidget` windows a native-looking frameless shell while keeping system drag, eight-direction resize, the DWM shadow, Aero Snap and Windows 11 Snap Layouts. Zero third-party dependencies, Qt 5.9+ / Qt 6, MIT.

![Three demo windows](docs/images/demo-windows.png)

<sub>Screenshot: Windows 11 / Qt 6.9.3 / 100% scaling</sub>

## Quick start

### Step 1: add the library

CMake (FetchContent):

```cmake
include(FetchContent)
FetchContent_Declare(winframeless
    GIT_REPOSITORY https://github.com/qiuyongjun/WinFrameless.git
    GIT_TAG v1.4.0)
FetchContent_MakeAvailable(winframeless)

target_link_libraries(MyApp PRIVATE WinFrameless::WinFrameless)
```

qmake: one line, `include(path/to/src/winframeless.pri)`. Other ways: [reference](docs/reference.md) (Chinese).

### Step 2: wire the window

Already have a title bar (a plain `QWidget` plus buttons in your `.ui` file):

```cpp
#include <winframeless.h>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    auto *helper = winframeless::FramelessWindow::install(this);  // must run before show()
    ui->setupUi(this);
    if (helper) {
        helper->attach(ui->titleBar, ui->btnMax);
        // The maximize button lives in the system non-client area; the library
        // forwards the click, so connect it to the system maximize toggle.
        connect(ui->btnMax, &QAbstractButton::clicked, helper,
                &winframeless::FramelessWindow::toggleMaximized);
    }
}
```

No title bar? Use the built-in `TitleBar` (minimize/maximize/close are wired for you):

```cpp
#include <winframeless_titlebar.h>

auto *helper = winframeless::FramelessWindow::install(this);  // must run before show()
if (!helper)
    return;

auto *bar = new winframeless::TitleBar(this);
bar->setTitle(QStringLiteral("My App"));
helper->attach(bar);
layout->insertWidget(0, bar);   // add it at the top of the window layout
```

### Step 3: run

Nothing else to do. A complete runnable version is below; check the [FAQ](docs/reference.md#常见问题) if something does not work.

## Complete minimal example

No `.ui` file required — one window plus a `TitleBar`:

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

This matches [`examples/minimal`](examples/minimal). To build and run it, see [Build](#build).

## Compatibility

| Item | Scope |
|------|-------|
| Platform | Windows 10/11; Qt 5 builds can go down to Windows 7 |
| Qt | Qt 5.9+ / Qt 6, C++11 and later |
| Window types | `QWidget` only (`QMainWindow` / `QDialog` / `QWidget`); **QML is not supported** |
| Compiler | MSVC 2015+; MinGW builds, but is not covered by CI |

Other platforms compile, but the enhancements are Windows-only; check `winframeless::FramelessWindow::isSupported()`. CI runs MSVC 2022 with Qt 5.15 and 6.9 against the library, examples, ctest and the qmake project.

## Notes

- **Windows + QWidget only**; QML / `QQuickWindow` is not supported
- `install()` must run before `show()`; a visible window reuses the existing instance only if it is already correctly installed, otherwise returns `nullptr`
- On non-Windows, check `isSupported()` first; otherwise the window becomes frameless but cannot be dragged
- Only blank title-bar space and `QLabel`s drag; buttons and inputs stay clickable

## Build

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=<Qt install dir>
cmake --build build
ctest --test-dir build -C Release --output-on-failure
```

Or use the preset (requires CMake 3.21+; run it in a VS developer prompt with `QT_ROOT_DIR` pointing at your Qt kit):

```bash
cmake --preset msvc
cmake --build --preset msvc
ctest --preset msvc
```

The preset builds into `build/msvc`; a manual build puts the library in `build/src` and the examples under `build/examples`. qmake users: `cd examples/demo && qmake demo.pro && nmake` (MinGW: `mingw32-make`).

## Docs

- [Reference](docs/reference.md) (Chinese): compatibility, integration options, title bar, API, FAQ, build and tests
- [Examples](examples): minimal, dialog, demo
- [Changelog](CHANGELOG.md) · [Contributing](CONTRIBUTING.md) · [MIT](LICENSE)
