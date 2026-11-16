# FramelessDemo

基于 Qt 的 Windows 无边框窗口方案与演示程序。核心是一个**无第三方依赖、组合式**的 `FramelessHelper`（仅依赖 Qt 与 Windows 系统库）：不侵入窗口继承体系，几行代码即可让 `QMainWindow` / `QDialog` / `QWidget` 获得原生质感的无边框窗口——支持边缘拖拽缩放、DWM 阴影、标题栏拖动、最大化边距补偿与跨 DPI 显示器适配。

由于方案保留了原生窗口样式位（`WS_THICKFRAME` / `WS_MAXIMIZEBOX`），系统级的 Aero Snap（拖到屏幕边缘分屏、`Win + 方向键`）同样可用。

## 功能特性

- **边缘拖拽缩放**：八方向命中测试，命中区宽度可调（默认 4 逻辑像素，内部按窗口 DPI 换算为物理像素比较）
- **DWM 阴影（Aero）**：保留系统阴影与动画，可运行时开关
- **标题栏拖动**：指定任意控件为标题栏；标题栏上的交互控件（按钮等）默认可正常点击，按需将子控件加入拖动白名单
- **标题栏按钮组**：把最大化按钮交给 helper 后，命中返回 `HTMAXBUTTON`，Win11 悬停即可弹出 Snap Layouts 贴靠布局，点击语义与系统按钮一致
- **最大化边距补偿**：修复无边框窗口最大化时内容越界被裁的经典问题
- **DPI 感知**：动态解析 `AdjustWindowRectExForDpi`，处理 `WM_DPICHANGED`，跨不同缩放率的显示器移动/最大化时边距正确；命中测试在非 100% 缩放（125%/150%/200%）下坐标换算一致
- **Win11 适配**：显式关闭系统圆角（`DWMWA_WINDOW_CORNER_PREFERENCE`），避免客户区直通窗口矩形时四角内容被裁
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

> Qt 5 接入方需在创建 `QApplication` 前设置 `Qt::AA_EnableHighDpiScaling`（Qt 6 默认启用），否则高 DPI 下控件不会按系统缩放渲染；本仓库 `main.cpp` 已处理。跨 DPI 边距补偿还要求进程具备 `PerMonitorV2` 感知，详见「已知限制」。

### 兼容性矩阵

| Qt | 编译器 | 系统 | 验证内容 |
|----|--------|------|----------|
| 6.9.3 | MSVC 2022 x64 | Windows 11 (build 26300) | 构建、运行、命中测试、最大化/还原、Win11 圆角关闭 |
| 5.9.8 | msvc2015_64 套件（VS2022 编译） | 同上 | 构建（运行未覆盖） |
| 5.x / 6.x | MinGW | — | 未实测 |

## 构建与运行

```bash
qmake FramelessDemo.pro
# MSVC: nmake 或 jom；MinGW: mingw32-make
```

程序启动后会同时显示三个演示窗口：

| 窗口 | 基类 | 演示内容 |
|------|------|----------|
| 主窗口 | `QMainWindow` | 交互面板：标题栏三键（最小化 / 最大化 / 关闭）、Aero 与可缩放开关、缩放边距与内容边距调节、操作日志、弹出模态子对话框 |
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
        // 可选：交给系统接管最大化按钮，Win11 才有贴靠布局
        m_helper.setMaximizeButton(ui->btnMaximize);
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

若宿主以 `QWidget` 为基类，需额外补 `Qt::Window` 标志——`QWidget` 默认按子部件处理，不会成为独立顶层窗口：

```cpp
class MyForm : public QWidget
{
    Q_OBJECT
public:
    MyForm(QWidget *parent = nullptr) : QWidget(parent), m_helper(this)
    {
        setWindowFlags(windowFlags() | Qt::Window | Qt::FramelessWindowHint
                       | Qt::WindowSystemMenuHint);
        // 其余步骤同上
    }
    // nativeEvent / event 转发同上
};
```

## FramelessHelper API

| 接口 | 说明 |
|------|------|
| `setResizable(bool)` | 是否允许边缘拖拽缩放，自动同步最大化按钮语义 |
| `isResizable() const` | 当前是否允许缩放 |
| `setResizeBorderWidth(int)` | 边缘命中区宽度（逻辑像素，默认 4） |
| `setTitleBar(QWidget*)` | 设置标题栏区域；标题栏上的交互控件默认不参与拖动。更换标题栏会清空已登记的拖动控件 |
| `addDragWidget(QWidget*)` | 将控件及其子控件加入可拖动白名单 |
| `setMaximizeButton(QWidget*)` | 把控件设为最大化按钮：命中返回 `HTMAXBUTTON`（Win11 贴靠布局），点击由 helper 转成该控件的 `click()`；传入 `nullptr` 取消 |
| `toggleMaximized()` | 在最大化与还原间切换，Windows 上走 `WM_SYSCOMMAND`，与双击标题栏完全一致 |
| `setAeroEnabled(bool)` | 控制系统非客户区样式与 DWM 阴影 |
| `isAeroEnabled() const` | 当前 Aero 开关状态 |
| `apply()` | 立即应用原生样式；通常无需手动调用，Show/WinIdChange 会自动应用，窗口尚未创建原生句柄时本次调用被跳过 |
| `setContentsMargins(...)` | helper 托管的内容边距，最大化时自动叠加边框补偿 |
| `contentsMargins() const` / `getContentsMargins(...)` | 读取去掉边框补偿后的内容边距 |
| `contentsRect() const` | 读取去掉边框补偿后的内容矩形 |
| `nativeEvent(...)` | 处理平台原生消息，未处理的消息交回 `QWidget` 派发 |
| `handleEvent(QEvent*)` | 窗口事件入口，处理状态变化与原生窗口重建 |
| `handleWindowStateChange()` | 仅处理窗口状态变化（进入全屏时清除最大化补偿），供不便覆写 `event()` 的场景使用 |

## 实现要点

方案的骨架是三条 Win32 消息：

- **`WM_NCCALCSIZE`**：直接返回 0，让客户区扩展到整个窗口，去掉系统标题栏与边框绘制；
- **`WM_NCHITTEST`**：自行命中测试——窗口边缘返回缩放光标方向，标题栏白名单区域返回 `HTCAPTION`（由系统接管拖动与 Aero Snap），其余交回 Qt。命中坐标取自消息参数而非 `QCursor::pos()`，保证触摸/笔输入与多显示器负坐标下正确；由于消息坐标是物理像素而 Qt 几何是设备无关像素，命中前会按窗口 DPR 换算；
- **`WM_SIZE` / `WM_DPICHANGED`**：最大化时按窗口所在显示器的 DPI 计算边框厚度并叠加到 `contentsMargins`，补偿被系统推出工作区的缩放边框；全屏时撤掉补偿。

几个值得注意的工程细节（源码注释中有完整说明）：

- 窗口**显示前**用 `setWindowFlags` 同步 Qt 标志，**显示后**改用 `SetWindowLongPtr` + `SetWindowPos(SWP_FRAMECHANGED)` 维护样式位，避免重建原生窗口导致闪烁与状态丢失；
- 原生样式**延迟到 `Show` / `WinIdChange` 应用**：setter 在窗口没有原生句柄时只记录状态。判断“无句柄”必须用 `internalWinId()` 而非 `windowHandle()`——原生句柄销毁后 `QWindow` 可能仍然存在，此时调用 `winId()` 会重建句柄并再次触发 Qt6 的原生兄弟窗口连坐（父窗口的子部件被原生化后可能截获鼠标消息）；接入方因此无需设置 `AA_DontCreateNativeWidgetSiblings`；
- `FramelessHelper` **独占管理**宿主窗口的 `contentsMargins`（基线在首次应用原生样式时采集，即 `setupUi` 之后，也可用 `setContentsMargins` 显式设定），不要绕过 helper 直接改窗口边距；
- Win11 的圆角由系统按 `WS_THICKFRAME` 自动施加，而本方案客户区直通窗口矩形，圆角会裁掉四角内容，因此应用样式时统一设置 `DWMWA_WINDOW_CORNER_PREFERENCE = DWMWCP_DONOTROUND`（Win10 上该属性不被识别，调用失败可忽略）；
- 命中 `HTMAXBUTTON` 的区域归系统所有，Qt 收不到鼠标事件，因此最大化按钮的按下/松开由 `WM_NCLBUTTONDOWN` / `WM_NCLBUTTONUP` 接管并转成控件的 `setDown()` 与 `click()`，双击消息一并吞掉以避免重复切换；
- 切换最大化状态用 `WM_SYSCOMMAND`（`SC_MAXIMIZE` / `SC_RESTORE`），而非 `showMaximized()`：后者对无边框窗口只把几何设成工作区、不置 `WS_MAXIMIZE`，`Win+Down` 还原与 `IsZoomed` 判定随之失效；而 `ShowWindow` 虽然置位正确，却不会让 Qt 侧状态跟随，最大化/还原字形不更新；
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
├── docs/
│   └── regression-checklist.md   # 改动后的手工回归清单
└── LICENSE
```

## 已知限制

- 仅 Windows 平台有实际效果：非 Windows 下可正常编译，但原生样式、命中测试与最大化边距补偿不会生效；
- 关闭 Aero（`setAeroEnabled(false)`）同时会失去系统阴影与最大化语义，属 Windows 原生样式约束；
- **Win11**：为保证内容不被裁切，系统圆角被显式关闭（窗口为直角）。设置过最大化按钮的窗口悬停该按钮会弹出 **Snap Layouts** 贴靠布局；未设置的窗口（如本仓库的 Dialog / Form 演示）没有 `HTMAXBUTTON` 命中，贴靠布局不可用——拖动到屏幕边缘的 Aero Snap 与 `Win + 方向键` 不受影响；
- **最大化按钮无悬停高亮**：命中 `HTMAXBUTTON` 的区域归系统所有，Qt 收不到 Enter/Leave，实测设置 `WA_UnderMouse` 也不足以驱动 QSS `:hover`。需要悬停反馈的接入方应自绘该按钮（其余标题栏按钮不受影响）；
- **最大化时的边框补偿带**：系统会把最大化窗口推出工作区约 8px，客户区需同步内缩，因此标题栏与窗口边缘之间会露出约 8px 的顶层窗口背景。若追求无缝观感，请把顶层窗口背景色设为与标题栏一致（如 `QMainWindow { background-color: #3a3a3a; }`）；
- **Qt 5 跨 DPI**：`AA_EnableHighDpiScaling` 只影响 Qt 内部缩放，不改变进程 DPI 感知级别。Qt 5 需在可执行文件中嵌入 `PerMonitorV2` 清单，`WM_DPICHANGED` 才会派发，跨屏 DPI 补偿才生效；Qt 6 已由框架配置为 `PerMonitorV2`，无需额外处理；
- 编码：源文件统一 UTF-8（MSVC 路径已配置 `/utf-8`，MinGW 已配置 `-finput-charset/-fexec-charset`）；MSVC 2015 下中文字面量建议经 `QString::fromUtf8` 构造，见 `mainwindow.cpp` 中的 `u8()` 辅助函数说明。

## 许可证

[MIT](LICENSE)
