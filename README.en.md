# WinFrameless

English | [中文](README.md)

A frameless-window library for Qt on Windows. Zero third-party dependencies. It gives existing `QMainWindow`, `QDialog` and `QWidget` windows a native-looking frameless shell while keeping system drag, eight-direction resize, the DWM shadow, Aero Snap and Windows 11 Snap Layouts.

![Three demo windows](docs/images/demo-windows.png)

<sub>Screenshot: Windows 11 / Qt 6.9.3 / 100% scaling</sub>

## Compatibility

| Item | Scope |
|------|-------|
| Platform | Windows 10/11; Qt 5 builds can go down to Windows 7 |
| Qt | Qt 5.9+ / Qt 6, C++11 and later |
| Windows | `QWidget` only (`QMainWindow` / `QDialog` / `QWidget`); **QML is not supported** |
| Compiler | MSVC 2015+ / MinGW |

It compiles on other platforms, but the frameless enhancements are Windows-only. Use `winframeless::FramelessWindow::isSupported()` to check.

## Features

- **Frameless windows** that keep the DWM shadow and window animations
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

Outputs: `build/src/WinFrameless.lib`, `build/examples/demo/WinFramelessDemo.exe`, `build/tests/WinFramelessTests.exe`.

qmake users: `cd examples/demo && qmake demo.pro && nmake` (MinGW: `mingw32-make`), or open `examples/demo/demo.pro` in Qt Creator.

## Integrate

### CMake

FetchContent is recommended (replace the URL with this repository):

```cmake
include(FetchContent)
FetchContent_Declare(winframeless
    GIT_REPOSITORY <your-repo-url>
    GIT_TAG v1.0.0)
FetchContent_MakeAvailable(winframeless)

target_link_libraries(MyApp PRIVATE WinFrameless::WinFrameless)
```

`add_subdirectory(path/to/WinFrameless)` is equivalent for a local checkout; after installing, `find_package(WinFrameless REQUIRED)` also works.

When consumed as a subdirectory, examples and tests are off by default. Turn them on with `WINFRAMELESS_BUILD_EXAMPLES` / `WINFRAMELESS_BUILD_TESTS`.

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

### Complete minimal example

No `.ui` file required:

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

A title bar that is a `QWidget` with buttons also works with no extra setup.

## API

| API | Purpose |
|-----|---------|
| `install(window)` | Sets the window flags and returns a window-owned helper; idempotent |
| `attach(titleBar, maxButton)` | Binds the title bar and maximize button in one call; passing `nullptr` clears an existing button |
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

- [Automated tests](tests/): built and run on Windows with Qt 5.15 and Qt 6.9; covers hit-test codes, hover signals, maximize/restore and `install()` lifetime. CI also builds the demo and the qmake project
- [Manual regression checklist](docs/regression-checklist.md)
- License: [MIT](LICENSE)
