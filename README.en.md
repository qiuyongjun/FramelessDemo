# WinFrameless

[![Windows](https://github.com/qiuyongjun/FramelessDemo/actions/workflows/windows.yml/badge.svg)](https://github.com/qiuyongjun/FramelessDemo/actions/workflows/windows.yml)

English | [中文](README.md)

A frameless-window library for Qt on Windows. Zero third-party dependencies. It gives existing `QMainWindow`, `QDialog` and `QWidget` windows a native-looking frameless shell while keeping system drag, eight-direction resize, the DWM shadow, Aero Snap and Windows 11 Snap Layouts.

![Three demo windows](docs/images/demo-windows.png)

<sub>Screenshot: Windows 11 / Qt 6.9.3 / 100% scaling</sub>

## Compatibility

| Item | Scope |
|------|-------|
| Platform | Windows 10/11; Qt 5 builds can go down to Windows 7 |
| Qt | Qt 5.9+ / Qt 6, C++11 and later |
| Window types | `QWidget` only (`QMainWindow` / `QDialog` / `QWidget`); **QML is not supported** |
| Compiler | MSVC 2015+; MinGW builds, but is not covered by CI |

It compiles on other platforms, but the frameless enhancements are Windows-only. Use `winframeless::FramelessWindow::isSupported()` to check.

CI covers MSVC 2022 with Qt 5.15 and 6.9, including the library, examples, ctest and both build paths. Qt 5.9 and MinGW are compatibility targets without continuous regression — please include your compiler version in any issue.

## Features

- **Frameless windows** that keep the DWM shadow and window animations
- **Ready-made title bar**: `TitleBar` ships the icon, title, minimize/maximize/close buttons and hover feedback
- **Drag & maximize**: drag the title bar, double-click or click the button, with Win11 Snap Layouts
- **Eight-direction resize** from any edge or corner
- **Maximized margin compensation** so content is never clipped
- **High-DPI aware** across monitors with different scale factors
- **Aero Snap**: screen-edge snapping and `Win + Arrow` work as usual
- **No third-party dependencies**: Qt and Windows system libraries only

## Build

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=<Qt install dir>
cmake --build build
ctest --test-dir build -C Release
```

Or use the preset (requires CMake 3.21+; run it in a VS developer prompt with `QT_ROOT_DIR` pointing at your Qt kit):

```bash
cmake --preset msvc
cmake --build --preset msvc
ctest --preset msvc
```

The preset builds into `build/msvc`, so its outputs live there (e.g. `build/msvc/examples/dialog/WinFramelessDialog.exe`).

Outputs of a manual build (`cmake -S . -B build`): `build/src/WinFrameless.lib`, `build/examples/demo/WinFramelessDemo.exe`, `build/examples/minimal/WinFramelessMinimal.exe`, `build/examples/dialog/WinFramelessDialog.exe`, `build/tests/WinFramelessTests.exe`.

qmake users: `cd examples/demo && qmake demo.pro && nmake` (MinGW: `mingw32-make`), or open `examples/demo/demo.pro` in Qt Creator.

## Integrate

### CMake

FetchContent is recommended (replace the URL with this repository):

```cmake
include(FetchContent)
FetchContent_Declare(winframeless
    GIT_REPOSITORY https://github.com/qiuyongjun/FramelessDemo.git
    GIT_TAG v1.3.0)
FetchContent_MakeAvailable(winframeless)

target_link_libraries(MyApp PRIVATE WinFrameless::WinFrameless)
```

`add_subdirectory(path/to/WinFrameless)` is equivalent for a local checkout; after installing, `find_package(WinFrameless REQUIRED)` also works. Install with `cmake --install build --prefix <dir>`, which only takes effect when `WINFRAMELESS_INSTALL` is `ON`.

When consumed as a subdirectory, examples, tests and install rules are off by default. Turn them on with `WINFRAMELESS_BUILD_EXAMPLES` / `WINFRAMELESS_BUILD_TESTS` / `WINFRAMELESS_INSTALL`.

### Build options

| Option | Default | Purpose |
|--------|---------|---------|
| `BUILD_SHARED_LIBS` | `OFF` | Builds a DLL when `ON`; public headers switch to import/export declarations |
| `WINFRAMELESS_INSTALL` | `ON` for top-level only | Registers `install()` rules; off when consumed as a subdirectory |
| `WINFRAMELESS_BUILD_EXAMPLES` | `ON` for top-level only | Builds the three examples |
| `WINFRAMELESS_BUILD_TESTS` | `ON` for top-level only | Builds and registers the ctest cases |

### qmake

```qmake
include(path/to/src/winframeless.pri)
```

## Wiring a window

Pick one of two styles.

### A. `install()` (recommended)

Call it in the constructor, before `show()`:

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

### Ready-made title bar

If you do not want to build one, use `TitleBar`:

```cpp
#include <winframeless_titlebar.h>

auto *bar = new winframeless::TitleBar(this);
bar->setTitle(QStringLiteral("My App"));
helper->attach(bar);   // wires the maximize button, hover feedback and maximizeRequested
```

The icon defaults to the host window's `windowIcon()`. All colors come from `QPalette`, so a dark title bar only needs a palette — no stylesheet. Long titles are elided, and the maximize glyph follows the window state.

A fixed-size dialog usually only needs the close button:

```cpp
bar->setMinimizeButtonVisible(false);
bar->setMaximizeButtonVisible(false);
```

When the window cannot maximize (`setResizable(false)` or Aero off), the maximize button is disabled automatically instead of remaining a dead key. See [`examples/dialog`](examples/dialog) for a runnable version.

### Complete minimal example

No `.ui` file required — one window plus a `TitleBar`, matching [`examples/minimal`](examples/minimal):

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

A hand-built `QWidget` title bar also works: `QLabel`s inside it are draggable automatically and buttons stay clickable.

## API

| API | Purpose |
|-----|---------|
| `install(window)` | Sets the window flags and returns a window-owned helper; idempotent, returns `nullptr` if the window is already visible |
| `TitleBar` | Ready-made title bar: icon, title, three caption buttons, hover and maximize glyph |
| `TitleBar` buttons | `setMinimizeButtonVisible` / `setMaximizeButtonVisible` / `setCloseButtonVisible` / `setMaximizeEnabled` |
| `attach(titleBar)` | Binds the title bar; a `TitleBar` is wired automatically, a plain one keeps any button already set |
| `attach(titleBar, maxButton)` | Explicit maximize button; only here does `nullptr` clear it |
| `setResizable(bool)` | Enables resize; disabling also removes maximize semantics |
| `setAeroEnabled(bool)` | Master switch for the system shadow and maximize semantics |
| `setResizeBorderWidth(int)` | Resize hit area in logical pixels, default 4 |
| `toggleMaximized()` | Maximize/restore through system semantics |
| `isSupported()` | Whether enhancements are active on this platform |
| `maximizeButtonHoverChanged(bool)` | Hover changes on the maximize button (system-owned area; draw it yourself) |
| `WINFRAMELESS_VERSION` | Compile-time version, comparable with `WINFRAMELESS_VERSION_CHECK(major, minor, patch)` |

## FAQ

**No hover highlight on the maximize button?** The system owns that area. Listen to `maximizeButtonHoverChanged` and paint the hover state yourself.

**An 8px border appears when maximized?** Set the top-level window background to the same color as the title bar.

**No shadow, or maximize does not work?** Aero may be disabled, or DWM composition is off.

**The title bar does not drag?** Check, in order: `attach()` is called after `setupUi()`; the title bar belongs to the host window; it is not an interactive widget such as a button (use `addDragWidget()` to opt one in explicitly).

**Does it work with QML?** No. Only QWidget windows are supported.

**Other platforms?** It compiles, but enhancements are Windows-only.

**Qt 5 cross-monitor DPI does not work?** Embed a `PerMonitorV2` manifest in the executable.

## More

- [Automated tests](tests/): built and run on Windows with Qt 5.15 and Qt 6.9; covers hit-test codes, hover signals, maximize/restore, `install()` lifetime and `TitleBar` wiring. CI also builds the demo, minimal, dialog and the qmake project
- Examples: [minimal](examples/minimal) (two-line setup), [dialog](examples/dialog) (fixed-size dialog), [demo](examples/demo) (hand-built title bar and runtime switches)
- [Manual regression checklist](docs/regression-checklist.md)
- [Changelog](CHANGELOG.md) · [Contributing](CONTRIBUTING.md)
- License: [MIT](LICENSE)
