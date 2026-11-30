# FramelessDemo

English | [中文](README.md)

A frameless-window solution and demo for Qt on Windows. At its core is `FramelessHelper`, a zero-dependency helper that gives `QMainWindow`, `QDialog` and `QWidget` a native-looking frameless window in a few lines — while keeping system drag, resize, shadow and Windows 11 Snap Layouts.

![Three demo windows](docs/images/demo-windows.png)

<sub>Screenshot: Windows 11 / Qt 6.9.3 / 100% scaling</sub>

## Features

- **Frameless windows** with DWM shadow and window animations
- **Drag & maximize**: drag the title bar to move, double-click or click the button to maximize, with Win11 Snap Layouts
- **Eight-direction resize**: drag any edge or corner to resize
- **Maximized margin compensation**: content is never clipped when maximized
- **High-DPI aware**: correct behavior across monitors with different scale factors
- **Aero Snap**: screen-edge snapping and `Win + Arrow` layouts work as usual
- **No third-party dependencies**: only Qt and Windows system libraries

## Demo

The app opens three windows on startup, one for each supported base class:

| Window | Base class | Description |
|--------|------------|-------------|
| Demo panel | `QMainWindow` | Title bar buttons, Aero/resize switches, margin controls, log, modal dialog |
| Static config | `QDialog` | No shadow, not resizable, title bar still draggable |
| Widget window | `QWidget` | Any `QWidget` subclass can opt in |

![Main window](docs/images/main-window.png)

## Run

```bash
qmake FramelessDemo.pro
# MSVC: nmake or jom; MinGW: mingw32-make
```

You can also open `FramelessDemo.pro` in Qt Creator and run it directly.

**Requirements**: Windows 10/11 (Qt 5 builds can go down to Windows 7); Qt 5.9+ or Qt 6; MSVC 2015+ or MinGW.

## Integrate

qmake — one line:

```qmake
include(path/to/FramelessBase/frameless.pri)
```

CMake — two lines:

```cmake
add_subdirectory(path/to/FramelessBase)
target_link_libraries(MyApp PRIVATE FramelessHelper::FramelessHelper)
```

Then wire up your window in two steps:

```cpp
// 1. Set the frameless flag before the window is shown
setWindowFlags(windowFlags() | Qt::FramelessWindowHint);
ui->setupUi(this);

// 2. Bind the title bar; the second argument is an optional Win11 maximize button
m_helper.attach(ui->titleBar, ui->btnMaximize);
```

Labels (`QLabel`) inside the title bar are draggable automatically, while buttons remain clickable. Native messages and window events are handled by the helper — no `nativeEvent()` or `event()` override needed.

### Complete minimal example

No `.ui` file required — just one window and one title bar:

```cpp
#include "FramelessHelper.h"

#include <QApplication>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>

class HelloWindow : public QWidget
{
public:
    HelloWindow() : m_helper(this)
    {
        // QWidget is a child widget by default; Qt::Window makes it top-level
        setWindowFlags(windowFlags() | Qt::Window | Qt::FramelessWindowHint);

        // Simplest title bar: the whole QLabel is draggable automatically
        auto *titleBar = new QLabel("Hello Frameless", this);
        titleBar->setFixedHeight(32);
        titleBar->setStyleSheet("background:#3a3a3a; color:white; padding-left:10px;");

        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(titleBar);
        layout->addStretch();

        m_helper.attach(titleBar);
    }

private:
    FramelessHelper m_helper;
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

If the title bar is a `QWidget` with buttons, those buttons also stay clickable without extra setup.

## FAQ

**Why is there no hover highlight on the maximize button?** The system owns that hit area. Listen to `maximizeButtonHoverChanged` and draw the hover state yourself.

**Why is there an 8px border when maximized?** Set the top-level window background to the same color as the title bar.

**No shadow, or maximize does not work?** Aero may be disabled, or DWM composition is off.

**Does it work with QML?** No. Only QWidget windows are supported.

**Other platforms?** It compiles, but frameless behavior is Windows-only. Use `FramelessHelper::isSupported()` to check.

**Qt 5 cross-monitor DPI does not work?** Embed a `PerMonitorV2` manifest in the executable.

## More

- [Automated tests](tests/): built and run on Windows with both Qt 5.15 and Qt 6.9; covers hit-test codes, hover signal, maximize/restore. CI also compiles the demo app
- [Manual regression checklist](docs/regression-checklist.md)
- License: [MIT](LICENSE)
