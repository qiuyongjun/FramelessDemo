# 参与贡献

## 构建与测试

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=<Qt 安装目录>
cmake --build build
ctest --test-dir build -C Release --output-on-failure
```

- 测试会创建真实窗口并通过 `WM_NCHITTEST` 验证命中码，需要可交互的桌面会话
  （Windows CI 的 `windows-latest` 满足；纯 SSH 会话不行）。
- qmake 路径也要能构建：`cd examples/demo && qmake demo.pro && nmake`。
  `.pri` 与 `CMakeLists.txt` 是两份独立配置，只改一份会让另一条路径失效。

## 兼容性底线

| 项目 | 约束 |
|------|------|
| Qt | 5.9 与 6.x 都要能编译；不使用 Qt 6 独有 API |
| C++ | C++11；不用 `std::optional`、结构化绑定等 |
| 平台 | 非 Windows 必须能编译通过（增强逻辑不生效） |
| 编码 | 源码 UTF-8；中文字面量沿用 `QString::fromUtf8`，避免 MSVC 2015 的 `u""` 缺陷 |

## 改动约定

- **行为变了，文档必须同一个提交里跟上**：README、`docs/reference.md`、头文件注释、
  `docs/regression-checklist.md` 任一受影响都要改。
- 涉及命中测试、窗口样式位、边距逻辑的改动，请按 `docs/regression-checklist.md`
  手工过一遍；自动化测试覆盖不到 DPI 与多屏组合。
- 注释写"为什么"，不写"是什么"。DWM 的坑（`WM_NCCALCSIZE`、DPI 换算、`WS_THICKFRAME`
  补偿）请在注释里留下依据，后来者才不会再踩一次。

## 提交信息

采用 Conventional Commits：`feat:` / `fix:` / `docs:` / `refactor:` / `test:` / `chore:`。
破坏性变更加 `!` 并在正文写 `BREAKING CHANGE:`。

## 提交前自检

- [ ] `ctest` 全绿
- [ ] CMake 与 qmake 两条路径都能构建
- [ ] Qt 5 与 Qt 6 至少各编译过一次（CI 会覆盖）
- [ ] 新增/变更的行为有对应断言或回归清单条目
- [ ] 文档与实现一致
