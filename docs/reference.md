# 参考

## 兼容性

| 项目 | 范围 |
|------|------|
| 平台 | Windows 10/11；Qt 5 构建可低至 Windows 7 |
| Qt | Qt 5.9+ / Qt 6，C++11 起 |
| 窗口 | `QWidget` 体系（`QMainWindow` / `QDialog` / `QWidget`）；**不支持 QML** |
| 编译器 | MSVC 2015+；MinGW 可编译，但未纳入 CI |

非 Windows 平台可以编译，但不会启用无边框增强。注意 `install()` 仍会设置 `Qt::FramelessWindowHint`，窗口会变成无边框，却没有原生拖动、缩放与阴影；需要原生行为时先用 `winframeless::FramelessWindow::isSupported()` 判断。

## 接入方式

README 的快速上手使用 FetchContent，其余方式如下。

### add_subdirectory

仓库在本地或作为 git submodule 时：

```cmake
add_subdirectory(path/to/WinFrameless)
target_link_libraries(MyApp PRIVATE WinFrameless::WinFrameless)
```

作为子目录接入时默认不构建示例与测试，也不注册安装规则；需要时显式打开 `WINFRAMELESS_BUILD_EXAMPLES` / `WINFRAMELESS_BUILD_TESTS` / `WINFRAMELESS_INSTALL`。

### find_package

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

### qmake

`.pri` 会自动加入源码、头文件搜索路径、系统库和 UTF-8 编译选项：

```qmake
include(path/to/src/winframeless.pri)
```

### 直接复制源码

把 `src/` 下的头文件和 cpp 加入工程，并链接 `dwmapi`、`user32`。

## 支持范围

库只处理顶层窗口的原生边框与标题栏；内容区控件不需要接入。

| 窗口 / 对象 | 支持 | 说明 |
|-------------|------|------|
| `QMainWindow` / `QDialog` / `QWidget` 顶层窗口 | 是 | `install()` 会为 `QWidget` 补齐 `Qt::Window` |
| `QWidget` 子控件 | 否 | 传入子控件会把它变成独立顶层窗口，不是给子控件加无边框 |
| QML / `QQuickWindow` | 否 | 库只处理 QWidget 体系 |
| `QWindow` / `QOpenGLWindow` | 否 | 不是 QWidget |
| `QQuickWidget` 作为内容 | 是 | 宿主窗口仍是 QWidget |
| `QDockWidget` / `QMdiSubWindow` | 否 | 属于子窗口，不是顶层窗口 |
| 原生 `QFileDialog` 等系统对话框 | 否 | 由系统绘制，Qt 无法控制 |
| `QMenu` / `QComboBox` 弹窗 | 否 | `Qt::Popup` 窗口，不应修改 |
| 多个顶层窗口 | 是 | 每个窗口分别 `install()`，各自持有 helper |

标题栏本身可以是任意 `QWidget`（必须是宿主窗口内的控件），内部控件按以下规则参与拖动：

| 标题栏内控件 | 行为 |
|--------------|------|
| 空白区域 | 可拖动窗口 |
| `QLabel` | 自动可拖（默认开启自动识别） |
| `QAbstractButton`（`QPushButton` / `QToolButton` / `QCheckBox` 等） | 可点击，不拖动 |
| `QLineEdit` / `QComboBox` / `QSlider` / `QTabBar` 等交互控件 | 可点击，不拖动 |
| 自定义绘制的装饰控件 | 默认不可拖，用 `addDragWidget()` 加入 |
| 最大化按钮 | 返回 `HTMAXBUTTON`，Win11 贴靠布局可用 |

内容区可以放任意 `QWidget`，不需要额外接入。需要从菜单栏、标签栏等交互控件上拖动窗口时，只能拖它们之外的标题栏空白区或 `QLabel`；把交互控件加入 `addDragWidget()` 会同时拿走它的点击。

### 作为成员写法

不使用 `install()` 时，把 helper 声明成窗口成员，并自行设置窗口标志：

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

两种写法二选一：`install()` 由窗口持有 helper，不需要额外成员；成员写法则要求 helper 先于窗口析构，声明为窗口成员即可满足。

构造函数会把 helper 挂为窗口的 QObject 子对象，因此不要把它创建为可能晚于窗口销毁的栈/局部对象，否则窗口析构会 `delete` 这个栈对象。可见窗口若已有实例但缺少无边框标志，`install()` 会按 fail-closed 返回 `nullptr`，不会在已显示的窗口上改标志。

### 标题栏接线

现成 `TitleBar`：`attach(bar)` 后最大化、最小化、关闭与悬停反馈都已接好，不需要额外代码。

固定尺寸对话框只保留关闭键：

```cpp
helper->setResizable(false);
bar->setMinimizeButtonVisible(false);
bar->setMaximizeButtonVisible(false);
```

窗口不可最大化（`setResizable(false)` 或关闭 Aero）时，最大化键自动置灰。图标默认取宿主窗口的 `windowIcon()` 并随其变化同步；显式 `setIcon()` 后不再跟随，传入空图标可恢复自动模式。颜色全部取自 `QPalette`，深色标题栏只需设置调色板。

自定义标题栏：最大化按钮位于系统接管的非客户区，点击由库转发为按钮的 `click()`，所以 `QAbstractButton` 必须由接入方连接：

```cpp
helper->attach(ui->titleBar, ui->btnMax);
connect(ui->btnMax, &QAbstractButton::clicked, helper,
        &winframeless::FramelessWindow::toggleMaximized);
connect(ui->btnMin, &QAbstractButton::clicked, this, &QWidget::showMinimized);
connect(ui->btnClose, &QAbstractButton::clicked, this, &QWidget::close);
```

若最大化按钮不是 `QAbstractButton`，点击时库会直接切换最大化状态。

## API 一览

| 接口 | 作用 |
|------|------|
| `install(window)` | 设好窗口标志并返回由窗口持有的实例，重复调用幂等；窗口已显示时仅在已正确接入时复用实例，否则返回 `nullptr`；标记为 `Q_REQUIRED_RESULT` |
| `TitleBar` | 现成标题栏：图标、标题、三键、悬停与最大化字形，接 `attach()` 即用 |
| `TitleBar` 按钮 | `setMinimizeButtonVisible` / `setMaximizeButtonVisible` / `setCloseButtonVisible` / `setMaximizeEnabled` |
| `attach(titleBar)` | 注册调用方提供的标题栏；`TitleBar` 自动接线，普通标题栏保留已设按钮 |
| `attach(titleBar, maxButton)` | 显式注册最大化按钮；`nullptr` 清空；按钮建议放在标题栏内 |
| `setResizable(bool)` | 是否允许缩放；关闭后同时失去最大化语义 |
| `setAeroEnabled(bool)` | 系统阴影与最大化语义的总开关 |
| `setResizeBorderWidth(int)` | 边缘命中区宽度，逻辑像素，默认 4 |
| `toggleMaximized()` | 走系统语义切换最大化/还原 |
| `isSupported()` | 当前平台是否启用增强 |
| `maximizeButtonHoverChanged(bool)` | 最大化按钮悬停变化（该区域归系统，需自绘） |
| `WINFRAMELESS_VERSION` | 编译期版本号，与 `WINFRAMELESS_VERSION_CHECK(major, minor, patch)` 比较 |

## 常见问题

**最大化按钮没有悬停高亮？** 该区域由系统接管；监听 `maximizeButtonHoverChanged` 信号即可自绘悬停效果。

**最大化后边缘露出约 8px 背景？** 把顶层窗口背景色设为与标题栏一致即可。

**没有阴影或无法最大化？** 可能关闭了 Aero 阴影，或系统未开启 DWM 合成。

**标题栏拖不动？** 依次确认：`attach()` 在 `setupUi()` 之后调用；标题栏是宿主窗口内的控件；标题栏上放的不是按钮等交互控件（需要时用 `addDragWidget()` 显式加入）。

**标题栏里的菜单、标签栏、搜索框能拖动窗口吗？** 不能。它们保持可点击，只有标题栏空白区和 `QLabel` 参与拖动；纯装饰控件可以用 `addDragWidget()` 加入，但不要把交互控件加进去，否则点击会被拖动抢走。

**`QMainWindow` 的菜单栏跑到标题栏上面了？** `QMainWindow` 会把 `QMenuBar` 放在 centralWidget 上方。把标题栏改用 `setMenuWidget()` 放到菜单栏位置，或把菜单栏并入内容区布局。

**能用于 QML 吗？** 目前仅支持 QWidget，不支持 `QQuickWindow`。

**其他平台可以用吗？** 可以编译，但只有 Windows 会启用无边框增强。`install()` 在非 Windows 上仍会设置无边框标志，却没有原生拖动、缩放与阴影，此时应先用 `isSupported()` 判断。

**Qt 5 跨屏 DPI 不生效？** 需要在可执行文件中嵌入 `PerMonitorV2` 清单。

## 构建与测试

从源码构建：

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=<Qt 安装目录>
cmake --build build
ctest --test-dir build -C Release --output-on-failure
```

或者用预设（要求 CMake 3.21+，在 VS 开发者命令行中运行，先把 `QT_ROOT_DIR` 指向 Qt 套件目录）：

```bash
cmake --preset msvc
cmake --build --preset msvc
ctest --preset msvc
```

预设的构建目录是 `build/msvc`，产物也在该目录下，例如 `build/msvc/examples/dialog/WinFramelessDialog.exe`。

手工构建（`cmake -S . -B build`）的产物：`build/src/WinFrameless.lib`、`build/examples/demo/WinFramelessDemo.exe`、`build/examples/minimal/WinFramelessMinimal.exe`、`build/examples/dialog/WinFramelessDialog.exe`、`build/tests/WinFramelessTests.exe`。

qmake 用户：`cd examples/demo && qmake demo.pro && nmake`（MinGW 用 `mingw32-make`），也可以用 Qt Creator 打开 `examples/demo/demo.pro`。

CI 覆盖范围：MSVC 2022 + Qt 5.15 / 6.9，包含库、示例、ctest 与 qmake 两条构建路径。Qt 5.9 与 MinGW 是兼容目标，没有持续回归——遇到问题请附上编译器版本提 issue。

## 构建选项

| 选项 | 默认 | 作用 |
|------|------|------|
| `BUILD_SHARED_LIBS` | `OFF` | `ON` 时构建 DLL，公开头文件自动切换导入/导出声明 |
| `WINFRAMELESS_INSTALL` | 仅顶层工程为 `ON` | 是否注册 `install()` 规则；作为子目录接入时默认关闭 |
| `WINFRAMELESS_BUILD_EXAMPLES` | 仅顶层工程为 `ON` | 构建三个示例 |
| `WINFRAMELESS_BUILD_TESTS` | 仅顶层工程为 `ON` | 构建并注册 ctest 用例 |

## 实现要点

- `WM_NCCALCSIZE` 返回 0，让客户区等于窗口矩形，从而去掉系统边框。
- `WM_NCHITTEST` 返回 `HTCAPTION` / `HTLEFT` 等命中码，把拖动、缩放和 `HTMAXBUTTON` 交给系统处理。命中坐标先 `ScreenToClient` 转为客户区物理像素，再按窗口 DPR 换算为逻辑像素，混合缩放多屏下仍与控件几何一致。
- DWM 扩展 1px 边框保留系统阴影；Win11 下关闭系统圆角，避免客户区直通窗口矩形时四角被裁。
- 非客户区悬停通过 `TrackMouseEvent(TME_NONCLIENT)` 登记 `WM_NCMOUSELEAVE`，指针直接移出窗口时也能清除最大化按钮高亮。
- 最大化时通过 `AdjustWindowRectExForDpi` 计算物理边框厚度，再用窗口实际 DPR 折算为逻辑像素补偿内容边距，避免内容越界被裁。

## 相关文档

- [README](../README.md)
- [手工回归清单](regression-checklist.md)
- [更新日志](../CHANGELOG.md)
