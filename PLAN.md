# C++ 游戏引擎学习计划

> 版本：2026-11-28
> 基线：本仓库当前快照（C++23 modules 骨架）+ 本机 Godot 源码里已完成的 `modules/myengine` 实验
> 假设：每周投入 10–15 小时，周期 9–12 个月；目标是「学会造引擎」，不是「复刻 Godot / UE」

---

## 0. 一句话结论

先用手写引擎走完 **2D 小游戏 → 3D 小游戏 → 工具链** 三段；Godot 源码只在「自己写到对应子系统」时按需精读。
现在不要通读 Godot，也不要把 Godot 当课程表——它是参考答案，不是教材。

三个总原则：

1. **引擎是手段，游戏是验收。** 每个阶段必须有一个能跑、能演示的垂直切片。
2. **一次只做一个子系统。** 先写 100–300 行的玩具版本，跑通后再抽象接口；接口由第二个实现倒逼出来。
3. **先 2D 后 3D，先 OpenGL 后 Vulkan，先单线程后多线程。** 任何“以后反正要重写”的顾虑，都不足以让你跳过可运行版本。

---

## 1. 现状盘点

### 1.1 本仓库

| 项 | 状态 |
|---|---|
| 语言/工具链 | C++23 + GCC 16.2 + CMake 4.5 + Ninja + vcpkg |
| 模块 | `Engine`（只有 `Application::log/run`）、`Engine.Logging`（只有声明） |
| 日志实现 | `engine/Log/Log.cpp` 为空；`Log.cppm` 缺 `<cstdint>/<string_view>/<format>/<source_location>`；`LogMacros.hpp` 里还是 `...` 占位 |
| 构建 | `engine/CMakeLists.txt` 只 glob `core/`，`Log/` 没进构建；`build/` 是迁移前的旧缓存 |
| 测试 | Catch2 冒烟测试一条 |
| 文档 | README 有定位，`PLAN.md`（本文件）待建立 |

结论：自研引擎处于 **第 0 天**，当前最重要的不是加功能，而是把工程基线打通。

### 1.2 Godot 侧（本机已有）

- `~/Documents/Workspace/Godot/godot`：Godot 4.7-stable-731 源码，已成功构建。
- 已写 `modules/myengine`：`MyNode`、`MyResource`、`EditorPlugin`、模块测试，并实际跑通“注册 → Inspector → `.tres` 加载 → 插件加载”链路。
- 已有一份 `ENGINE_LEARNING_PATH.md`（启动链、帧循环、对象模型、渲染/物理调用链、30 天路线）。

结论：Godot 的“源码构建 + 模块二次开发”已经走过一轮，不需要再开一条“通读源码”的线。
那份文档适合当**索引/地图**，不适合当主课程；本计划会把它的内容拆到对应阶段按需使用。

---

## 2. 总路线图

| 阶段 | 周期 | 主题 | 验收 Demo | 对应 Godot 阅读 |
|---|---|---|---|---|
| P0 工程基线 | 1–2 周 | 构建、日志、断言、测试、内存跟踪 | `ctest` 全绿 + sandbox 正常启停 | 暂不读 |
| P1 平台与主循环 | 2 周 | 窗口、输入、时间、固定步长 | 可交互窗口 + FPS/帧时间 | `main/main.cpp` 启动链 |
| P2 2D 渲染 | 3–4 周 | OpenGL、SpriteBatch、纹理、文字 | 1 万精灵 60fps + 文字 | `RenderingServer` canvas 部分 |
| P3 场景/资源/第一个游戏 | 4–5 周 | 对象模型、场景树、资源、线程池 | 完整 Breakout/Pong | Object/Node/SceneTree/Resource |
| P4 3D 渲染 | 5–6 周 | 数学、Mesh、PBR、阴影、裁剪 | glTF 模型查看器 | `renderer_rd/` 一个 pass |
| P5 物理与动画 | 5–6 周 | 碰撞、求解器、角色控制、骨骼动画 | 角色在物理地面行走 | PhysicsServer / AnimationMixer |
| P6 脚本/UI/工具/音频 | 5–6 周 | Lua、ImGui 编辑器、音频、打包 | 不改代码做关卡 | GDScript VM / EditorPlugin |
| P7 生产化 | 持续 | Vulkan、多线程、GPU-driven、网络 | 性能报告 / jam 游戏 | RenderingDevice / WorkerThreadPool |

按每周 12 小时估算约 9–12 个月；每周 20 小时以上可压到 7–8 个月。
每个阶段最后 20% 时间固定用来做 demo、补测试、写复盘，不追加新功能。

---

## 3. 分阶段任务

### P0 · 工程基线（1–2 周）

目标：让“写代码 → 构建 → 测试 → 运行”这条链路稳定到不需要再想它。

- [ ] 重新 configure：设置 `VCPKG_ROOT`，用 `CMakePresets.json` 重建 `build/`（旧缓存路径已失效）。
- [ ] 修 `engine/CMakeLists.txt`：让 `Log/` 也进入 glob，或改成显式列出源文件（推荐显式，构建更可预测）。
- [ ] 完成 `Engine.Logging`：
  - `Log.cppm` 补 `module;` + 必要 include，或统一 `import std;`（二选一，不要混用两套实体）。
  - 实现 `to_string`、`Logger::log/write`、`core_logger()`、`client_logger()`。
  - 补全 `LogMacros.hpp` 的 `APP_LOG_*`，`NDEBUG` 下剥离 Trace/Debug。
- [ ] 加 `engine/core/Types.hpp`（`f32/u32/u64/Handle<T>`）、`Assert.hpp`（`ENGINE_ASSERT/ENSURE`）、`Time.hpp`。
- [ ] Debug 下统计 `new/delete` 次数与字节数（重载全局 `operator new/delete` 或 arena 计数器）。
- [ ] Catch2 测试：日志级别过滤、格式化参数、Release 剥离。
- [ ] 加 ASan/UBSan 的 CMake preset；clang-format；clang-tidy（先只开少量检查）。
- [ ] 写 `docs/ARCHITECTURE.md` 初版：分层图 + “谁能依赖谁”的规则。

**验收**：`cmake --preset default && cmake --build --preset default && ctest` 全绿；Release 下 `ENGINE_LOG_TRACE` 不进二进制；sandbox 正常打印并退出。

**这一阶段不要做**：抽象 RHI、引入 ECS、接 Vulkan、写编辑器。

---

### P1 · 平台层与主循环（2 周）

目标：把“引擎”从“一个会打印的类”变成“一个会跑帧的程序”。

- 用 SDL3（vcpkg 里有）封装：`Window`、`Input`、`Event`、`FileSystem`。
- `Application` 生命周期固定为：`init → update(dt) → render → shutdown`。
- 主循环：事件泵 → 固定步长 update（accumulator）→ render；单帧 dt 上限 0.25s，避免断点后“追帧爆炸”。
- 输入：键盘/鼠标/手柄状态 + action map（先硬编码，再读 JSON）。
- 帧统计：FPS、CPU 帧时间、固定步长次数；先打印，后面接 ImGui。

**验收**：窗口可缩放/全屏切换；WASD 有响应；固定 60Hz 更新；掉帧时逻辑不变慢。

**Godot 对照（只读一次，90 分钟）**：`platform/linuxbsd/godot_linuxbsd.cpp:main` → `Main::setup/setup2/start` → `OS::run` → `Main::iteration`。重点看“平台层如何把事件送进引擎”，不要看平台细节。

---

### P2 · 2D 渲染最小闭环（3–4 周）

目标：一个能画游戏画面的 2D 渲染器。

- OpenGL 4.6 + glad（想跳过驱动细节可用 bgfx，但至少手写过一次 VAO/VBO/纹理）。
- `Shader`：编译、链接、错误日志、uniform 设置；支持热重载更好。
- `Texture`：`stb_image` 加载、图集、采样参数。
- `SpriteBatch`：动态 VBO、按层/纹理排序、一次 draw call 画大量精灵。
- `Camera2D`：正交投影、缩放、跟随。
- 文字：`stb_truetype` 生成字形图集。
- 调试绘制：线、矩形、圆、网格。
- `Framebuffer`：离屏渲染 + viewport，为后面的后处理铺路。

**验收**：1 万个精灵稳定 60fps；像素风缩放正确；中文/英文文字可显示；用 RenderDoc 抓一帧能解释每个 draw call。

**Godot 对照**：`RenderingServer` 的 canvas API + `RendererCanvasCull` 的批处理思路。只带走“命令与 GPU 解耦、按材质/纹理合批”这两个概念，不读 RD 后端。

---

### P3 · 对象模型、场景、资源与第一个游戏（4–5 周）

目标：把渲染器变成“能组织游戏内容”的引擎，并完成第一个完整游戏。

**对象模型（先做减法）**

| 方案 | 优点 | 缺点 | 建议 |
|---|---|---|---|
| Node 树 | 直观、易做编辑器、适合场景 | 深继承、缓存不友好 | **先做这个** |
| 纯 ECS | 数据局部性好、易扩展 | 上手慢、工具链要求高 | 在 sandbox 写一个小 demo 理解即可 |
| 混合（Node + 可选组件） | 兼顾两者 | 设计要克制 | **最终采用** |

- `Object` 基类：类型 id、名字、生命周期；资源用侵入式 `Ref<T>`，实体/组件用带 generation 的 `Handle<T>`。
- `Node`：parent/children、transform、`enter_tree/ready/update/render` 通知；删除用延迟队列。
- `World/Scene`：节点树 + 系统调度；先单线程。
- `AssetManager`：路径 → 资源缓存、引用计数、异步加载占位；先同步实现，接口留异步。
- 场景序列化：JSON 起步（人可读、好调试），字段带版本号；后面再考虑二进制。
- 线程池 + Job 系统：主线程提交，worker 执行，结果回主线程。
- 事件/消息队列：输入、碰撞、脚本回调统一走队列，避免到处直接调用。

**游戏**：Breakout 或 Pong，要求 3 关、UI、音效、暂停、通关/失败、存档。

**验收**：不依赖引擎源码就能改关卡 JSON；ASan 下无泄漏；连续玩 10 分钟不崩；帧率稳定。

**Godot 对照（本阶段精读重点）**：
`core/object/object.h/.cpp`、`ref_counted.h`、`class_db.h`、`variant/variant.h`、
`core/io/resource.h`、`resource_loader.h`、`scene/main/node.h/.cpp`、`scene_tree.h/.cpp`。
问题只有一个：**Godot 如何用“注册表 + 引用计数 + 通知”把对象、脚本、编辑器串起来？**

---

### P4 · 3D 渲染（5–6 周）

目标：理解现代实时渲染管线，而不是“能显示模型”。

- 数学：`vec2/3/4`、`mat3/4`、`quat`、`Transform`、`Ray/AABB/Frustum`（自己写，glm 只用来对答案）。
- Mesh：顶点布局、索引、submesh、法线/切线/UV。
- Material/Shader：uniform/UBO、纹理槽、宏变体。
- PBR：Cook-Torrance、IBL（先近似）、HDR、tonemap、gamma。
- 阴影：CSM 或单级 shadow map；阴影 acne/peter-panning 调试。
- 裁剪：视锥裁剪、层/距离排序、instancing。
- 后处理：bloom、FXAA（可选）。
- RenderGraph 雏形：pass 声明读写资源，自动排序/别名。
- 资源：glTF（cgltf）+ 图片（stb）。

**验收**：glTF 模型查看器，轨道相机、PBR、阴影、1000 个实例 60fps；能画出一帧的 pass 顺序。

**Godot 对照**：`servers/rendering/renderer_rd/` 里挑一个 pass（如 `forward_clustered` 或 shadow）读；`renderer_scene_cull` 看“场景如何变成 draw call”；`RenderingDevice` 只看资源创建/屏障的概念。不要试图读完整个 RD。

---

### P5 · 物理与动画（5–6 周）

目标：让 3D 世界“可交互”。

**物理**
- 积分器（半隐式欧拉）、固定步长 + 渲染插值。
- Broadphase：BVH 或 uniform grid。
- Narrowphase：AABB/OBB、球/胶囊、SAT 或 GJK/EPA。
- 接触求解：顺序冲量、摩擦、恢复系数、sleeping。
- 查询：raycast、shape cast、overlap。
- 角色控制器：`move_and_slide` 风格，斜坡/台阶/跳跃。

**动画**
- 骨骼、蒙皮矩阵、clip 采样、循环。
- 混合：1D/2D blend、crossfade。
- 状态机：idle/walk/run/jump。
- 可选：root motion、IK、动画事件。

**验收**：胶囊角色在物理地面上行走/跳跃/上台阶，动画随速度混合；调试绘制碰撞体。

**Godot 对照**：`servers/physics_3d/` 接口 + `modules/godot_physics_3d/` 或 `modules/jolt_physics/` 的二选一实现；`scene/3d/physics/` 看场景层如何包服务器；`scene/animation/animation_mixer.*` 看混合结构。

---

### P6 · 脚本、UI、工具与音频（5–6 周）

目标：从“引擎 demo”变成“能做游戏的产品”。

- 音频：miniaudio；混音总线、音量、3D 衰减、流式音乐。
- 脚本：Lua + sol2（实用）或自写 bytecode VM（教学价值高）；绑定注册、热重载、错误栈。
- UI：运行时用简单 retained UI；编辑器用 ImGui（docking）。
- 编辑器：Hierarchy、Inspector、Scene View、Gizmo、Play-in-Editor、Undo/Redo。
- 打包：资源 pak、相对路径、跨平台构建。
- 调试：控制台、日志面板、性能面板、崩溃转储。

**验收**：不改 C++ 就能搭一个关卡、挂脚本、调参数、打包运行。

**Godot 对照**：`modules/gdscript/` 的 tokenizer → parser → analyzer → compiler → VM 流水线；`editor/editor_node.*` + `editor/plugins/editor_plugin.*`；`editor/import/` 看资源导入管线。

---

### P7 · 生产化（持续）

按兴趣选 1–2 条，不要全做：

- Vulkan 后端（挂在 P2 定义的 RHI 后面，验证抽象是否成立）。
- 多线程渲染：命令录制、WorkerThreadPool、双缓冲。
- GPU-driven：indirect draw、compute culling。
- ECS 性能优化：archetype/chunk、SoA、job 化。
- 网络：帧同步或状态同步。
- 工具：Tracy、CI、自动化测试、崩溃上报。
- 发布：参加一次 game jam，用自己的引擎做完并发布。

**验收**：一份性能对比报告，或一个真正发布的小游戏。

---

## 4. 每周节奏

| 时间 | 内容 |
|---|---|
| 8–10 h | 写代码（当前阶段任务） |
| 1–2 h | 读资料/源码（带着具体问题） |
| 1 h | 写笔记/ADR/复盘 |

- 每周至少一次“可运行提交”，不要连续两周只在重构。
- 每阶段结束打 git tag：`p0-baseline`、`p1-loop`……
- 每阶段写一页复盘：做了什么、卡在哪、下阶段砍什么。
- 卡住超过 2 小时：先写最小复现，再查资料；超过 1 天：换任务或降级方案。

---

## 5. 工程原则

1. **分层单向依赖**：`core → platform → render/asset/physics/audio → scene → game`；`core` 不依赖任何上层。
2. **所有权明确**：`unique_ptr` 拥有；`Ref<T>` 共享资源；`Handle<T>` 弱引用/实体索引；禁止到处 `shared_ptr`。
3. **热路径不分配**：每帧循环里避免 `new`、`std::string` 拼接、`std::function` 拷贝；用 arena/pool/固定缓冲。
4. **错误处理**：引擎内部不用异常；用 `std::expected<T, E>` + 断言 + 日志。资源加载失败要可恢复。
5. **接口由实现倒逼**：第二个后端出现前，不要设计“万能 RHI”。
6. **可测试**：数学、序列化、资源缓存、输入映射这些纯逻辑必须能脱离窗口测试。
7. **先测量再优化**：Tracy/perf/RenderDoc 至少用一个；没有数据的优化一律不做。
8. **模块边界用目录表达**：一个目录一个 CMake target 或至少一个清晰的 include 规则。

建议目录（沿用现有小写风格，`Log` 可保持）：

```
engine/
  core/        Types, Assert, Memory, Log, Time, Math, Containers
  platform/    Window, Input, FileSystem, Thread
  render/      RHI, Renderer2D, Renderer3D, Shader, Texture, Framebuffer
  asset/       AssetManager, loaders (json/gltf/image/audio)
  scene/       Node, World, Components, Serialization
  physics/     World, Colliders, Solver, Queries
  audio/       Device, Mixer, Clip
  script/      VM, Bindings
  ui/          Runtime UI, Debug Draw
sandbox/       demos/00_window, 01_triangle, ...
tests/
docs/
  ARCHITECTURE.md
  adr/
  notes/
```

---

## 6. 技术选型

| 领域 | 先选 | 以后可换 | 说明 |
|---|---|---|---|
| 窗口/输入 | SDL3 | 平台原生 | vcpkg 可装，跨平台省时间 |
| 图形 API | OpenGL 4.6 + glad | Vulkan / bgfx | 先求反馈快；Vulkan 放 P7 |
| 数学 | 自写 | glm 对答案 | 自己写才知道坑 |
| 图片/字体 | stb_image / stb_truetype | 自写解码 | 不要在这里耗时间 |
| UI/编辑器 | ImGui + docking | 自绘 | 工具不是学习目标 |
| 测试 | Catch2（已有） | — | 保持 |
| 日志 | 自写（已有） | spdlog | 自写是为了学设计 |
| 脚本 | Lua + sol2 | 自写 VM | 先跑通绑定，再考虑造 VM |
| 音频 | miniaudio | — | 单头文件，够用 |
| 性能 | Tracy | perf/RenderDoc | 至少在 P4 前接入 |
| 物理 | 自写 | Jolt | 先写小球/胶囊，别一上来上 Jolt |

---

## 7. 资料清单（按阶段取用，不要一次全看）

**总纲**
- Jason Gregory, *Game Engine Architecture*（3rd ed.）：**不当教材通读，当参考手册按阶段查**。第一年总预算 15–20 小时。
  - P0：第 5 章 Engine Support Systems（内存、字符串、容器、配置）
  - P1：第 7 章 The Game Loop、第 8 章 Human Interface Devices
  - P2：第 10 章 The Rendering Engine 只读“引擎分层/渲染管线概览”，实现仍以 LearnOpenGL 为主
  - P3：第 6 章 Resources and the File System、第 14–15 章 Gameplay Systems
  - P4：第 10 章重读（材质/光照/裁剪）+ 第 4 章 3D Math 按需查
  - P5：第 11 章 Animation、第 12 章 Collision and Rigid Body
  - P6：第 9 章 Tools、第 13 章 Audio
  - 注意：多线程/job system、data-oriented、Vulkan/DX12、现代 GI 部分偏旧，需另补资料
- Eric Lengyel, *Foundations of Game Engine Development*（Vol.1 数学、Vol.2 渲染）
- Robert Nystrom, *Game Programming Patterns*（免费在线；组件、事件、更新方法）

**渲染**
- LearnOpenGL（完整过一遍，P2 的主要教材）
- *Real-Time Rendering* 4th（查阅，不必线性读）
- vkguide.dev / Vulkan Tutorial（P7 再看）
- Filament 文档（PBR/材质系统设计参考）

**物理/动画**
- Ian Millington, *Game Physics Engine Development*
- Gaffer on Games 的物理/积分文章
- Jolt Physics 源码（P5 对照，不要求读完）

**架构/数据导向**
- Richard Fabian, *Data-Oriented Design*
- Sander Mertens, *ECS FAQ*
- Handmade Hero（Casey Muratori）、Ryan Fleury 的博客、Our Machinery 文章

**可读代码库（按体量排序）**
- raylib（小，适合看“一个引擎能多简单”）
- sokol（更小，看平台/渲染抽象）
- Hazel（教学向，看工程组织，深度一般）
- bgfx（看跨后端抽象）
- Filament（看现代渲染器工程化）
- Bevy / Fyrox（看 ECS/场景的另一种解法）
- Godot（看完整引擎的分层与工具链）
- Unreal / O3DE（只在需要某个子系统时查，不通读）

---

## 8. 反模式（明确禁止）

1. **先写编辑器**：没有游戏内容时，编辑器是空转。
2. **过早抽象 RHI**：第二个后端没出现前，接口大概率是错的。
3. **自己造 std/容器**：可以用 `std::vector`，先测量再换。
4. **过早 ECS / 多线程 / Vulkan**：会把“不会”伪装成“架构复杂”。
5. **没有游戏验证**：连续两个月不做一个能玩的东西，方向大概率跑偏。
6. **照抄 Godot/UE 的宏、GC、ClassDB**：它们的约束和你不同。
7. **工具链折腾超过一周**：能构建就继续，完美构建系统不是学习目标。
8. **只读不写**：读完 Godot 不等于会写引擎，必须当天写 50–150 行实验。
9. **追求 3A 特性**：nanite、Lumen、全局光照、网络同步，至少 P7 再碰。
10. **不做性能测量**：凭感觉优化通常更慢。

---

## 9. 最近两周任务（从当前代码直接开始）

### 第 1 周：让仓库绿起来

- [ ] `export VCPKG_ROOT=...`，删掉或重配 `build/`，跑通 `cmake --preset default`。
- [ ] `engine/CMakeLists.txt` 接入 `Log/`。
- [ ] 修 `Log.cppm` 的 include/import，补 `Log.cpp` 实现。
- [ ] 补全 `LogMacros.hpp`。
- [ ] `sandbox/main.cpp` 用 `ENGINE_LOG_INFO` 输出，`tests` 加一条日志测试。
- [ ] 加 `.clang-format`，跑一遍格式化。

### 第 2 周：工程基线

- [ ] `Types.hpp`、`Assert.hpp`、`Time.hpp`。
- [ ] Debug 内存计数。
- [ ] ASan/UBSan preset，`ctest` 在 sanitizer 下通过。
- [ ] `docs/ARCHITECTURE.md` 分层图。
- [ ] 定下 P1 的窗口库（建议 SDL3），在 vcpkg 里加依赖并跑通空窗口。

完成标志：`ctest` 绿、sanbox 能开窗、日志可用、架构图能讲清楚“谁依赖谁”。

---

## 10. Godot 源码怎么读

详细方法、文件清单、6 次阅读 session 见 [`docs/GODOT_READING.md`](docs/GODOT_READING.md)。

一句话版本：

- **要读，但只读“自己刚写过对应玩具”的部分**；总预算 40–60 小时/年，单次 90 分钟。
- **不要通读，不要从 `main.cpp` 顺序读到结尾，不要读 master。**
- 每次只回答一个问题：画调用链 → gdb 验证 → 写 1 页取舍笔记 → 在自己引擎写 50–150 行实验。
- 先读 `.h` 的接口和注释，再读 `.cpp`；先读 `register_*_types.cpp` 建立类目录。
- 不抄 `GDCLASS`/`ClassDB`/`Variant`/自定义容器；只带走分层、所有权、RID/handle、资源缓存这些原则。

---

## 11. 里程碑检查表

- [ ] P0：构建/测试/日志/断言稳定，架构图完成。
- [ ] P1：窗口 + 输入 + 固定步长主循环。
- [ ] P2：1 万精灵 60fps + 文字 + RenderDoc 能解释一帧。
- [ ] P3：完整 2D 小游戏，关卡 JSON 可改，ASan 无泄漏。
- [ ] P4：glTF PBR 查看器 + 阴影 + 1000 实例。
- [ ] P5：物理角色 + 动画混合。
- [ ] P6：不改代码做关卡 + 脚本 + 打包。
- [ ] P7：Vulkan/多线程/GPU-driven 至少一项 + 发布一个 jam 游戏。
- [ ] 全程：每阶段一篇复盘；Godot 阅读笔记不少于 6 篇。
