# FramelessDemo

[English](README.en.md) | 中文

Windows 下的 Qt 无边框窗口方案与演示程序。核心是一个零第三方依赖的 `FramelessHelper`，几行代码即可让 `QMainWindow`、`QDialog`、`QWidget` 拥有原生质感的无边框外观，同时保留系统拖动、缩放、阴影与 Windows 11 贴靠布局。

![三个演示窗口](docs/images/demo-windows.png)

<sub>截图环境：Windows 11 / Qt 6.9.3 / 100% 缩放</sub>

## 功能

- **无边框窗口**：保留 DWM 系统阴影与窗口动画
- **拖动与最大化**：拖动标题栏移动，双击或点击按钮最大化，支持 Win11 Snap Layouts
- **八方向缩放**：窗口四边与四角均可拖拽调整大小
- **最大化边距补偿**：最大化时内容不被裁切
- **高 DPI 适配**：不同缩放率的显示器之间移动、最大化时表现正确
- **Aero Snap**：拖到屏幕边缘分屏、`Win + 方向键` 贴靠均可用
- **零第三方依赖**：只需 Qt 与 Windows 系统库

## 运行效果

程序启动后同时显示三个窗口，分别演示三种宿主基类：

| 窗口 | 基类 | 说明 |
|------|------|------|
| 演示面板 | `QMainWindow` | 标题栏三键、Aero/缩放开关、边距调节、操作日志、模态子对话框 |
| 静态配置 | `QDialog` | 无阴影、不可缩放，标题栏仍可拖动 |
| Widget 窗口 | `QWidget` | 任意 `QWidget` 派生类均可接入 |

![主窗口](docs/images/main-window.png)

## 快速运行

```bash
qmake FramelessDemo.pro
# MSVC：nmake 或 jom；MinGW：mingw32-make
```

也可以用 Qt Creator 打开 `FramelessDemo.pro` 直接运行。

**环境要求**：Windows 10/11（Qt 5 构建可低至 Windows 7）；Qt 5.9+ 或 Qt 6；MSVC 2015+ 或 MinGW。

## 接入项目

qmake 加入一行：

```qmake
include(path/to/FramelessBase/frameless.pri)
```

CMake 加入两行：

```cmake
add_subdirectory(path/to/FramelessBase)
target_link_libraries(MyApp PRIVATE FramelessHelper::FramelessHelper)
```

窗口代码只需两步：

```cpp
// 1. 显示前设置无边框标志
setWindowFlags(windowFlags() | Qt::FramelessWindowHint);
ui->setupUi(this);

// 2. 绑定标题栏；第二个参数是可选的 Win11 最大化按钮
m_helper.attach(ui->titleBar, ui->btnMaximize);
```

标题栏中的文字（`QLabel`）自动支持拖动，按钮保持可点击，无需额外配置。原生消息与窗口事件由 helper 自动接管，不需要覆写 `nativeEvent()` 或 `event()`。

### 完整最小示例

不依赖 `.ui` 文件，一个窗口、一个标题栏即可运行：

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
        // QWidget 默认是子部件，Qt::Window 使它成为独立窗口
        setWindowFlags(windowFlags() | Qt::Window | Qt::FramelessWindowHint);

        // 最简单的标题栏：整块 QLabel 自动成为拖动区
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

标题栏换成含按钮的 `QWidget` 时，按钮同样无需额外处理，保持可点击。

## 常见问题

**最大化按钮没有悬停高亮？** 该区域由系统接管；监听 `maximizeButtonHoverChanged` 信号即可自绘悬停效果。

**最大化后边缘露出约 8px 背景？** 把顶层窗口背景色设为与标题栏一致即可。

**没有阴影或无法最大化？** 可能关闭了 Aero 阴影，或系统未开启 DWM 合成。

**能用于 QML 吗？** 目前仅支持 QWidget，不支持 QQuickWindow。

**其他平台可以用吗？** 可以编译，但只有 Windows 会启用无边框增强；可用 `FramelessHelper::isSupported()` 判断。

**Qt 5 跨屏 DPI 不生效？** 需要在可执行文件中嵌入 `PerMonitorV2` 清单。

## 更多

- [自动化测试](tests/)：Windows 上以 Qt 5.15 与 Qt 6.9 分别构建运行，覆盖命中码、悬停信号、最大化/还原；CI 同时编译演示程序
- [手工回归清单](docs/regression-checklist.md)
- 许可证：[MIT](LICENSE)
