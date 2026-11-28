# EngineLearning · C++ 游戏引擎学习项目

> 2026-11-06 从 `~/Documents/Workspace/engine-learning/` 迁入 WorkBuddy 工作空间。

## 定位

C++ 游戏引擎学习项目：亲手造一个现代 C++ 引擎骨架（区别于 Game/ 的 Godot 侧学习）。
在「一个月计划（2026-10-20～11-19）」中被列为顺延线之一（原计划中的「engine-learning 任务 1.2」）。

## 当前状态（迁移时快照）

- git 仓库，2 个提交：
  - `01dd626` feat: C++23 modules engine skeleton
  - `3695d89` refactor: apply skeleton review fixes
- 结构：`engine/core`、`engine/Log`（未入库，untracked）、`sandbox/`、`tests/`
- 工具链：CMake + CMakePresets + vcpkg（`vcpkg.json` + `vcpkg-configuration.json`）

## 待办

- [x] **任务 1.2**：完成 `engine/Log` 并接入 CMake（见 `PLAN.md` P0）
- [ ] `engine/Log` 加入版本控制
- [x] 学习路线图：[`PLAN.md`](PLAN.md)（2026-11-28）
- [x] Godot 源码阅读方法：[`docs/GODOT_READING.md`](docs/GODOT_READING.md)

## 构建注意

- `build/` 里的 CMakeCache 带旧绝对路径（目录已迁移），**首次构建需重新 configure**（删 build 或换 preset）
- 本机 vcpkg 实际在 `/home/hermes/Documents/Tools/vcpkg`，配置前需要：
  `export VCPKG_ROOT=/home/hermes/Documents/Tools/vcpkg`
- 本机 `/tmp` 只有 10M：构建临时目录设到 home 下（`export TMPDIR=~/tmp`）
- vcpkg 安装目录随仓库一起迁移，相对路径不受影响

## 编辑器（Neovim / clangd）

- 先 `cmake --preset default` 生成 `build/compile_commands.json`
- 项目根目录的 `.clangd` 已指定 `CompilationDatabase: build`
- clangd 需要 `--experimental-modules-support`（已在 nvim 配置里）；修改后 `:LspRestart`
- 首次打开会花几秒构建 `std` / `Engine` 的 PCM 缓存，之后走缓存

## 与其他工作区的关系

- `~/WorkBuddy/Game/`：Godot 侧的游戏框架，引擎设计可对照其分层（core/data/gameplay/ui 单向依赖）
- `~/WorkBuddy/System/.workbuddy/memory/`：桌面环境与工具链坑记录
