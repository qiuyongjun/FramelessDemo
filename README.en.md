# WinFrameless

[![Windows](https://github.com/qiuyongjun/FramelessDemo/actions/workflows/windows.yml/badge.svg)](https://github.com/qiuyongjun/FramelessDemo/actions/workflows/windows.yml)

English | [中文](README.md)

A frameless-window library for Qt on Windows. It gives existing `QMainWindow`, `QDialog` and `QWidget` windows a native-looking frameless shell while keeping system drag, eight-direction resize, the DWM shadow, Aero Snap and Windows 11 Snap Layouts.

Zero third-party dependencies, Qt 5.9+ / Qt 6, MIT.

![Three demo windows](docs/images/demo-windows.png)

<sub>Screenshot: Windows 11 / Qt 6.9.3 / 100% scaling</sub>

## Compatibility

| Item | Scope |
|------|-------|
| Platform | Windows 10/11; Qt 5 builds can go down to Windows 7 |
| Qt | Qt 5.9+ / Qt 6, C++11 and later |
| Window types | `QWidget` only (`QMainWindow` / `QDialog` / `QWidget`); **QML is not supported** |
| Compiler | MSVC 2015+; MinGW builds, but is not covered by CI |

Other platforms compile, but the enhancements are Windows-only; check `winframeless::FramelessWindow::isSupported()`. CI runs MSVC 2022 with Qt 5.15 and 6.9 against the library, examples, ctest and the qmake project.

## Integration

Pick one way to bring the library into your project. FetchContent is recommended for new projects; `add_subdirectory`, qmake or copying the sources work for existing or offline setups.

> Do not want to choose? Use option 1 for a new project, style A for window wiring, and `TitleBar` if you do not have a title bar.

CMake integration requires 3.16+; `CMakePresets.json` in this repository requires 3.21+.

### 1. CMake FetchContent (recommended)

Best for new projects; CMake fetches and builds the dependency automatically:

```cmake
include(FetchContent)
FetchContent_Declare(winframeless
    GIT_REPOSITORY https://github.com/qiuyongjun/FramelessDemo.git
    GIT_TAG v1.3.0)
FetchContent_MakeAvailable(winframeless)

target_link_libraries(MyApp PRIVATE WinFrameless::WinFrameless)
```

### 2. add_subdirectory

Use this when the repository is already local or included as a git submodule:

```cmake
add_subdirectory(path/to/WinFrameless)
target_link_libraries(MyApp PRIVATE WinFrameless::WinFrameless)
```

When consumed as a subdirectory, examples, tests and install rules are off by default. Turn them on with `WINFRAMELESS_BUILD_EXAMPLES` / `WINFRAMELESS_BUILD_TESTS` / `WINFRAMELESS_INSTALL`.

### 3. find_package

Use this when the library is installed into a system or custom prefix and shared by multiple projects. Run the install from the library checkout with `WINFRAMELESS_INSTALL` enabled:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=<Qt install dir> -DWINFRAMELESS_INSTALL=ON
cmake --build build
cmake --install build --prefix <install dir>
```

Consumer side:

```cmake
find_package(WinFrameless REQUIRED)
target_link_libraries(MyApp PRIVATE WinFrameless::WinFrameless)
```

### 4. qmake

The `.pri` adds sources, include paths, system libraries and UTF-8 compile options:

```qmake
include(path/to/src/winframeless.pri)
```

### 5. Copy the sources

Add the headers and cpp files under `src/` to your project and link `dwmapi` and `user32`.

## Wiring a window

First, what the two calls do:

| Call | Responsibility |
|------|----------------|
| `install(window)` | Removes the system frame, sets window flags, hooks native messages, handles maximized margins and DPI; creates no UI |
| `attach(titleBar, maxButton)` | Registers your title-bar widget and maximize button; blank areas and `QLabel`s become the drag region, and the button becomes the system maximize button |

`ui->titleBar` is not a special widget — it is the plain `QWidget` you place in the window; `ui->btnMax` is a button inside it. The library does not create them unless you use the built-in `TitleBar`.

Typical structure:

```text
QMainWindow
└─ centralWidget
   └─ QVBoxLayout
      ├─ titleBar (QWidget, usually fixed height 32)
      │  ├─ icon / title QLabel
      │  └─ minimize / maximize / close buttons
      └─ content
```

Both must be inside the host window. `titleBar` can be anywhere, but only its blank areas and `QLabel`s become the drag region; interactive controls stay clickable, and decorative custom widgets need `addDragWidget()`. It usually sits at the top. Keep `btnMax` inside the title bar; placing it in the content area still hits, but that area is then treated as a system caption button and is not recommended.

Pick one of two styles.

### A. install() (recommended)

Call it in the window constructor, before `show()`:

```cpp
#include <winframeless.h>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    auto *helper = winframeless::FramelessWindow::install(this);
    ui->setupUi(this);
    if (helper)   // install() refuses and returns nullptr when the window is already visible
        helper->attach(ui->titleBar, ui->btnMax);
}
```

`install()` adds `Qt::FramelessWindowHint`, `Qt::WindowSystemMenuHint` and, for `QWidget` subclasses, `Qt::Window`. The helper is owned by the window, so no extra member is needed; repeated calls return the same instance.

**Timing matters**: `install()` must run before `show()`. Changing window flags on a visible window destroys and recreates the native window, so the library returns `nullptr` and leaves the window untouched.

### B. As a member

The helper must outlive the window's destruction, which a member declaration guarantees:

```cpp
class MainWindow : public QMainWindow
{
    // ...
private:
    winframeless::FramelessWindow m_helper;
};

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), m_helper(this)
{
    // Flags must be set before the native window is created
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint | Qt::WindowSystemMenuHint);

    ui->setupUi(this);
    m_helper.attach(ui->titleBar, ui->btnMax);
}
```

Labels (`QLabel`) in the title bar are draggable automatically; buttons stay clickable. Native messages and window events are handled by the helper — no `nativeEvent()` or `event()` override is needed.

## Title bar

### Ready-made title bar (optional)

If you do not want to build one, use `TitleBar`:

```cpp
#include <winframeless_titlebar.h>

auto *bar = new winframeless::TitleBar(this);
bar->setTitle(QStringLiteral("My App"));
helper->attach(bar);   // helper comes from install()
```

Add it to the top of the window layout (`layout->addWidget(bar)`). The icon, title, minimize/maximize/close buttons and hover feedback are included; all colors come from `QPalette`, so a dark title bar only needs a palette.

A fixed-size dialog usually only needs the close button:

```cpp
helper->setResizable(false);
bar->setMinimizeButtonVisible(false);
bar->setMaximizeButtonVisible(false);
```

When the window cannot maximize (`setResizable(false)` or Aero off), the maximize button is disabled automatically instead of remaining a dead key.

### Custom title bar

Any `QWidget` can be the title bar, but it must be a child of the host window; otherwise hit testing will not work. Pass the maximize button explicitly with the two-argument `attach()`:

```cpp
helper->attach(ui->titleBar, ui->btnMax);
```

- `attach(titleBar)`: a `TitleBar` is wired automatically; a plain title bar keeps any button already set via `setMaximizeButton()`.
- `attach(titleBar, maxButton)`: sets the maximize button explicitly; `nullptr` clears it.
- Blank title-bar space and `QLabel`s drag; `QAbstractButton`, `QLineEdit`, `QComboBox`, `QTabBar` and other interactive controls stay clickable and do not drag.
- Add purely decorative custom widgets with `addDragWidget()`; do not add interactive controls or their clicks will be taken over by dragging.
- The maximize button lives in the system-owned non-client area, so Qt receives no Enter/Leave; listen to `maximizeButtonHoverChanged` if you need hover visuals.

See [`examples/demo`](examples/demo) for a runnable version.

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

## Build options

| Option | Default | Purpose |
|--------|---------|---------|
| `BUILD_SHARED_LIBS` | `OFF` | Builds a DLL when `ON`; public headers switch to import/export declarations |
| `WINFRAMELESS_INSTALL` | `ON` for top-level only | Registers `install()` rules; off when consumed as a subdirectory |
| `WINFRAMELESS_BUILD_EXAMPLES` | `ON` for top-level only | Builds the three examples |
| `WINFRAMELESS_BUILD_TESTS` | `ON` for top-level only | Builds and registers the ctest cases |

## Boundaries

- **Windows + QWidget only**; QML / `QQuickWindow` is not supported
- `install()` must be called before `show()`; it returns `nullptr` for a visible window
- Only blank title-bar space and `QLabel`s drag; buttons, inputs and other interactive controls stay clickable
- Other platforms compile, but there is no native drag, resize or shadow
- Qt 5 needs a `PerMonitorV2` manifest for cross-monitor DPI

## Docs

- [Reference](docs/reference.md) (Chinese): compatibility, support matrix, API, FAQ, build and tests
- [Examples](examples): minimal, dialog, demo
- [Changelog](CHANGELOG.md) · [Contributing](CONTRIBUTING.md) · [MIT](LICENSE)
