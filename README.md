# FramelessDemo

基于 Qt 的 Windows 无边框窗口方案与演示程序。核心是一个**无第三方依赖、组合式**的 `FramelessHelper`（仅依赖 Qt 与 Windows 系统库）：不侵入窗口继承体系，几行代码即可让 `QMainWindow` / `QDialog` / `QWidget` 获得原生质感的无边框窗口——支持边缘拖拽缩放、DWM 阴影、标题栏拖动、最大化边距补偿与跨 DPI 显示器适配。

由于方案保留了原生窗口样式位（`WS_THICKFRAME` / `WS_MAXIMIZEBOX`），系统级的 Aero Snap（拖到屏幕边缘分屏、`Win + 方向键`）同样可用。

## 功能特性

- **边缘拖拽缩放**：八方向命中测试，命中区宽度可调（默认 4 逻辑像素）
- **DWM 阴影（Aero）**：保留系统阴影与动画，可运行时开关
- **标题栏拖动**：指定任意控件为标题栏；标题栏上的交互控件（按钮等）默认可正常点击，按需将子控件加入拖动白名单
- **最大化边距补偿**：修复无边框窗口最大化时内容越界被裁的经典问题
- **DPI 感知**：动态解析 `AdjustWindowRectExForDpi`，处理 `WM_DPICHANGED`，跨不同缩放率的显示器移动/最大化时边距正确
- **原生窗口重建自愈**：Qt 重建原生窗口（`Show` / `WinIdChange`）后自动重应用样式位
- **运行时切换不闪烁**：窗口显示后通过 `SetWindowLongPtr` 维护样式，避开 `setWindowFlags` 重建原生窗口的副作用
- **兼容性**：Qt 5 / Qt 6；提供 MSVC 与 MinGW 编译配置（当前在 MSVC 下验证）；`NativeEventResult` 类型按 Qt 版本自动适配

## 环境要求

| 项目 | 要求 |
|------|------|
| 操作系统 | Windows 7+（Qt 5）；Windows 10+（Qt 6）；DWM 阴影需开启 Aero |
| Qt | 5.9 及以上，Qt 6 可用 |
| 编译器 | MSVC（Qt 5：2015+，Qt 6：2019+）或 MinGW |
| 链接库 | `dwmapi`、`user32`（`.pro` 已配置） |

> 验证环境：Qt 5.9.8 与 Qt 6.9.3（MSVC 2022 x64，Release）。老版本 Windows 上缺失 `AdjustWindowRectExForDpi` / `GetDpiForWindow` 导出时，代码会动态解析并自动回退，不会导致程序无法加载。

> Qt 5 接入方需在创建 `QApplication` 前设置 `Qt::AA_EnableHighDpiScaling`（Qt 6 默认启用），否则高 DPI 下控件不会按系统缩放渲染；本仓库 `main.cpp` 已处理。

## 构建与运行

```bash
qmake FramelessDemo.pro
# MSVC: nmake 或 jom；MinGW: mingw32-make
```

程序启动后会同时显示三个演示窗口：

| 窗口 | 基类 | 演示内容 |
|------|------|----------|
| 主窗口 | `QMainWindow` | 交互面板：Aero / 可缩放开关、缩放边距与内容边距调节、操作日志、弹出模态子对话框 |
| 第二窗口 | `QDialog` | 静态组合：关闭阴影 + 禁止缩放，标题栏可拖动、× 可关闭 |
| 第三窗口 | `QWidget` | 任意 `QWidget` 派生类均可接入，标题栏与关闭按钮完整 |

## 快速上手

只需将 [`FramelessBase/`](FramelessBase/) 下的两个文件加入项目，组合三步接入：

```cpp
class MyWindow : public QMainWindow
{
    Q_OBJECT
public:
    MyWindow(QWidget *parent = nullptr) : QMainWindow(parent), m_helper(this)
    {
        // 1. 设置无边框标志（须在显示前完成，避免重建原生窗口）
        setWindowFlags(windowFlags() | Qt::FramelessWindowHint);
        m_helper.setResizable(true);      // 可选：边缘缩放
        m_helper.setAeroEnabled(true);    // 可选：DWM 阴影

        // 2. 指定标题栏；需要参与拖动的子控件加入白名单
        m_helper.setTitleBar(ui->titleBar);
        m_helper.addDragWidget(ui->titleLabel);
    }

protected:
    // 3. 转发原生消息与窗口事件
    bool nativeEvent(const QByteArray &eventType, void *message,
                     FramelessHelper::NativeEventResult *result) override
    { return m_helper.nativeEvent(eventType, message, result); }

    bool event(QEvent *event) override
    { m_helper.handleEvent(event); return QMainWindow::event(event); }

private:
    FramelessHelper m_helper;
};
```

Windows 下还需链接 `dwmapi` 与 `user32` 系统库（本仓库 `.pro` 已配置）。

## FramelessHelper API

| 接口 | 说明 |
|------|------|
| `setResizable(bool)` | 是否允许边缘拖拽缩放，自动同步最大化按钮语义 |
| `setResizeBorderWidth(int)` | 边缘命中区宽度（逻辑像素，默认 4） |
| `setTitleBar(QWidget*)` | 设置标题栏区域；标题栏上的交互控件默认不参与拖动。更换标题栏会清空已登记的拖动控件 |
| `addDragWidget(QWidget*)` | 将控件及其子控件加入可拖动白名单 |
| `setAeroEnabled(bool)` | 控制系统非客户区样式与 DWM 阴影 |
| `apply()` | 立即应用原生样式；通常无需手动调用，Show/WinIdChange 会自动应用，窗口尚未创建原生句柄时本次调用被跳过 |
| `setContentsMargins(...)` | helper 托管的内容边距，最大化时自动叠加边框补偿 |
| `nativeEvent(...)` | 处理平台原生消息，未处理的消息交回 `QWidget` 派发 |
| `handleEvent(QEvent*)` | 窗口事件入口，处理状态变化与原生窗口重建 |

## 实现要点

方案的骨架是三条 Win32 消息：

- **`WM_NCCALCSIZE`**：直接返回 0，让客户区扩展到整个窗口，去掉系统标题栏与边框绘制；
- **`WM_NCHITTEST`**：自行命中测试——窗口边缘返回缩放光标方向，标题栏白名单区域返回 `HTCAPTION`（由系统接管拖动与 Aero Snap），其余交回 Qt。命中坐标取自消息参数而非 `QCursor::pos()`，保证触摸/笔输入与多显示器负坐标下正确；
- **`WM_SIZE` / `WM_DPICHANGED`**：最大化时按窗口所在显示器的 DPI 计算边框厚度并叠加到 `contentsMargins`，补偿被系统推出工作区的缩放边框；全屏时撤掉补偿。

几个值得注意的工程细节（源码注释中有完整说明）：

- 窗口**显示前**用 `setWindowFlags` 同步 Qt 标志，**显示后**改用 `SetWindowLongPtr` + `SetWindowPos(SWP_FRAMECHANGED)` 维护样式位，避免重建原生窗口导致闪烁与状态丢失；
- 原生样式**延迟到 `Show` / `WinIdChange` 应用**：setter 在窗口没有原生句柄时只记录状态。判断“无句柄”必须用 `internalWinId()` 而非 `windowHandle()`——原生句柄销毁后 `QWindow` 可能仍然存在，此时调用 `winId()` 会重建句柄并再次触发 Qt6 的原生兄弟窗口连坐（父窗口的子部件被原生化后可能截获鼠标消息）；接入方因此无需设置 `AA_DontCreateNativeWidgetSiblings`；
- `FramelessHelper` **独占管理**宿主窗口的 `contentsMargins`（基线取构造时快照），不要绕过 helper 直接改窗口边距；
- `FramelessHelper` 不持有宿主窗口的所有权，生命周期不得晚于 owner；推荐作为窗口成员使用；
- 拦截时机是 `event()` 而非 `changeEvent()`：`Show` / `WinIdChange` 不会派发给 `changeEvent`，但原生窗口重建后必须在这两个时机重应用样式位。

## 目录结构

```
FramelessDemo/
├── FramelessBase/          # 核心库：仅需这两个文件即可集成到你的项目
│   ├── FramelessHelper.h
│   └── FramelessHelper.cpp
├── mainwindow.*            # 演示 1：交互式主窗口（QMainWindow）
├── demodialog.*            # 演示：模态子对话框（QDialog）
├── dialog.*                # 演示 2：静态配置窗口（QDialog）
├── form.*                  # 演示 3：QWidget 基类窗口
├── main.cpp
├── FramelessDemo.pro
└── LICENSE
```

## 已知限制

- 仅 Windows 平台有实际效果：非 Windows 下可正常编译，但原生样式、命中测试与最大化边距补偿不会生效；
- 关闭 Aero（`setAeroEnabled(false)`）同时会失去系统阴影与最大化语义，属 Windows 原生样式约束；
- 编码：源文件统一 UTF-8（MSVC 路径已配置 `/utf-8`，MinGW 已配置 `-finput-charset/-fexec-charset`）；MSVC 2015 下中文字面量建议经 `QString::fromUtf8` 构造，见 `mainwindow.cpp` 中的 `u8()` 辅助函数说明。

## 许可证

[MIT](LICENSE)
