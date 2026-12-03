# 更新日志

本项目遵循 [语义化版本](https://semver.org/lang/zh-CN/)。

## [未发布]

### 修复

- 最大化按钮悬停高亮可能残留：非客户区未调用 `TrackMouseEvent`，系统不会投递
  `WM_NCMOUSELEAVE`，指针直接移出窗口后无法清除悬停态
- `Windows.h`、`dwmapi.h`、`windowsx.h` 移出 `namespace winframeless`，避免 Win32
  声明被包进命名空间后与同编译单元的其它头文件冲突
- `.pri` 按 Qt 主版本选择 C++ 标准，避免 Qt 6 宿主工程被降级到 C++11
- `TitleBar` 被重新设置父窗口后，最大化字形与宿主状态同步失效
- `install()` 在可见窗口已有实例但缺少无边框标志时改为 fail-closed 返回 `nullptr`，
  与"窗口已显示不改标志"的契约一致
- 明确 helper 的 QObject 持有语义与栈对象生命周期限制
- 最大化按钮延时切换改用 `QPointer` 守卫，helper 先于按钮销毁时不再悬空访问
- 最大化按钮在按钮销毁或 helper 析构时复位按压、捕获与悬停状态
- `FramelessWindow` 析构时不再发出 `maximizeButtonHoverChanged`：宿主先 `delete ui`
  再析构成员 helper 时，外部槽不会再访问已释放控件
- 命中测试坐标改为先 `ScreenToClient` 转为客户区物理像素、再按窗口 DPR 换算，
  修复窗口位于原点非零且缩放不同的副屏时拖动、边缘缩放与最大化按钮的命中偏移
- 最大化边距的物理→逻辑换算改用窗口实际 DPR，并在 `WM_DPICHANGED` 后按更新后的
  DPR 重算一次，修复 `QT_SCALE_FACTOR` 或 Qt 5 未开启高 DPI 缩放时内容被裁切或留白
- 隐藏的标题栏不再参与 `HTCAPTION` 命中，避免吞掉内容区点击
- `TitleBar` 自动图标改由宿主 `windowIconChanged` 驱动，传入空图标恢复自动模式
- 同步 `install()` 在可见窗口上的契约描述（头文件、README、参考文档）

### 变更

- `FramelessWindow` 构造时即把 owner 设为 QObject 父对象，`install()` 与成员写法
  共用同一套持有语义；`install()` 可识别成员写法的实例，不再重复挂接
- `nativeEvent()` / `handleEvent()` / `handleWindowStateChange()` 标注为内部入口，
  库已自动接管，手动调用会重复处理
- 库自身开启 `/W4` 或 `-Wall -Wextra`；CI 增加 Qt 6 Debug 构建轮次
- 测试改用事件驱动等待，补充非客户区悬停清除、成员写法复用与生命周期断言

## [1.4.0] - 2026-11-30

### 新增

- GitHub Actions 发布流程：推送 `v*` tag 时自动从 CHANGELOG 生成 GitHub Release

### 变更

- `FramelessWindow::install()` 标记 `Q_REQUIRED_RESULT`，忽略返回值会在支持的编译器上产生警告
- 仓库更名为 WinFrameless，README 徽章、FetchContent 地址与文档链接同步更新

### 文档

- README 改为三步上手的引导式结构：引入库、窗口接线、运行；细节统一收进 `docs/reference.md`
- 明确自定义标题栏的按钮接线：最大化按钮需把 `clicked` 连接到 `toggleMaximized()`，
  最小化/关闭按普通控件连接
- 支持矩阵、接入方式、成员写法、TitleBar 使用细节、API、FAQ、构建选项归档到 `docs/reference.md`
- 明确非 Windows 平台的 `install()` 行为与标题栏交互控件的拖动规则

## [1.3.0] - 2026-11-30

### 新增

- `BUILD_SHARED_LIBS=ON` 支持：公开头文件通过 `WINFRAMELESS_EXPORT` 切换导入/导出声明，
  可以构建 DLL；静态库行为不变
- `WINFRAMELESS_INSTALL` 选项：安装规则默认只在顶层工程生成
- `examples/dialog`：固定尺寸 `QDialog` 示例（仅关闭键的标题栏）
- `CMakePresets.json`：`msvc` 预设，含 configure / build / test 三段

### 变更

- **构建行为**：`add_subdirectory` / FetchContent 接入时默认不再注册 `install()` 规则，
  不再把本库装进消费方的安装树；需要时显式 `-DWINFRAMELESS_INSTALL=ON`
- `CMakePresets.json` 要求 CMake 3.21+（工程本身仍为 3.16+）
- CI 的 configure/build/test 改走 `msvc` 预设，与本地共用一条配置路径；
  构建失败时仍把错误行输出为 annotation

### 修复

- 共享库构建下示例与测试启动即失败（`0xc0000135`，状态码含义为找不到 DLL）：
  构建后把 `WinFrameless.dll` 拷到各可执行文件目录；CI 增加一轮 `BUILD_SHARED_LIBS=ON`
- README 接入示例补 `install()` 判空：窗口已显示时 `install()` 返回 `nullptr`，
  原示例直接解引用会崩溃
- 英文 README 兼容性表格表头错位：`Windows` → `Window types`
- 移除误入库的 `aqtinstall.log`，`.gitignore` 增加 `*.log`

## [1.2.0] - 2026-11-30

### 新增

- `TitleBar::setMinimizeButtonVisible()` / `setMaximizeButtonVisible()` / `setCloseButtonVisible()`：
  固定尺寸的对话框可以只保留关闭键
- `TitleBar::setMaximizeEnabled()`：置灰最大化按钮；窗口不可最大化（关闭可缩放或 Aero）时
  由 `FramelessWindow` 自动同步，不再留下点不动的死键
- 三个标题栏按钮补充无障碍名称

### 构建

- 演示程序的 `ui_*.h` 改为 `qt5_wrap_ui` / `qt6_wrap_ui` 显式生成，修复 CMake 4 + Qt5 下
  AUTOUIC 不生成头文件导致的构建失败
- CI 改用 Ninja 单配置生成器；构建失败时把错误行输出为 annotation

## [1.1.0] - 2026-11-30

### 新增

- `winframeless::TitleBar`：开箱可用的标题栏，含图标、标题、最小化/最大化/关闭三键、
  悬停反馈与最大化字形同步；颜色取自 `QPalette`，深色标题栏无需样式表
- `FramelessWindow::install(window)`：自动设置窗口标志并由窗口持有，重复调用幂等
- `WINFRAMELESS_VERSION` / `WINFRAMELESS_VERSION_CHECK(major, minor, patch)` 版本宏
- `titleBar()` / `maximizeButton()` / `resizeBorderWidth()` 读取接口
- `examples/minimal`：两行接入的可运行示例
- 根 `CMakeLists.txt`、`find_package(WinFrameless)` 导出包、ctest 接入

### 变更

- **破坏性**：库更名为 WinFrameless，类改为 `winframeless::FramelessWindow`，
  头文件改为 `winframeless.h`，qmake 入口改为 `src/winframeless.pri`
- `attach(titleBar)` 不再清空已设置的最大化按钮；只有 `attach(titleBar, nullptr)` 才清空
- CMake 优先复用宿主已找到的 Qt，避免 Qt 5 / Qt 6 混链

### 修复

- `install()` 在窗口已显示时 fail-closed，不再改标志导致窗口被隐藏
- 宿主绕过 helper 修改 `contentsMargins` 后，最大化还原不再用旧基线覆盖

## [1.0.0] - 2026-11-30

首个版本：Windows 下的 Qt 无边框窗口库，支持拖动、八向缩放、DWM 阴影、
Aero Snap、Win11 贴靠布局、最大化边距补偿与高 DPI 多屏。
