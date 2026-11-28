# Godot 源码阅读指南

> 配套 [`PLAN.md`](../PLAN.md) 使用。
> 本机源码：`~/Documents/Workspace/Godot/godot`（当前 4.7-stable-731）。
> 仓库根目录已有一份 `ENGINE_LEARNING_PATH.md`：那是**地图**，本文是**时间表和方法**。

---

## 0. 先回答：要不要读？

**要读，但只在三种目的下读：**

| 目的 | 值得读吗 | 怎么读 |
|---|---|---|
| 学架构与设计取舍 | 非常值得 | 精读 10–15 个核心文件 + 6 条调用链 |
| 学某个子系统的具体实现 | 值得，但要先有自研 toy | 只读对应模块的一个 pass/一条路径 |
| 做 Godot 二次开发（模块/插件） | 必须读 | 按模块读，和“学造引擎”是两条线 |

**不要做的事：**

- 不要通读。Godot 4.x 含 `thirdparty/` 有数百万行；去掉第三方后仍有几十万行，通读不现实。
- 不要从 `main.cpp` 顺序读到结尾。那是“读完了”，不是“学会了”。
- 不要读 `master`/`4.8-dev`。固定一个 tag（本机 4.7-stable-731 就够），否则路径和行号一直漂。
- 不要在自己还没写过渲染器/场景树/资源系统时，先去读对应的大模块。没有锚点，读完就忘。
- 不要把 Godot 当性能标杆。它的很多抽象是为编辑器、多平台、脚本服务，不是为最快运行时。

**时间预算：** 40–60 小时/年，平均每月 4–6 小时；单次 90 分钟，最多 2 小时。
这只占总学习时间的 5%–10%，主线仍然是写自己的引擎。

**读完的判定**（不是“读完文件”）：

1. 不看源码能画出调用链；
2. 能用自己的话解释它为什么这样分层；
3. 能在自己引擎里写出 50–150 行的简化版；
4. 能说出“我采用/不采用，代价是什么”。

---

## 1. 什么时候读什么（按自研引擎阶段）

| 自研阶段 | 你当时的问题 | 去 Godot 看什么 | 只带走什么 | 预算 |
|---|---|---|---|---|
| P0 工程基线 | 暂无 | 不读 | — | 0 |
| P1 平台与主循环 | 平台层怎么把事件送进引擎？帧循环怎么组织？ | `platform/linuxbsd/godot_linuxbsd.cpp`、`main/main.cpp`、`core/os/main_loop.h`、`core/os/os.h` | 启动/帧循环分层；固定步长与渲染分离 | 2 h |
| P2 2D 渲染 | 绘制命令怎么和 GPU 解耦？怎么合批？ | `servers/rendering/rendering_server.h`（canvas 部分）、`renderer_canvas_cull.*`、`scene/main/canvas_item.cpp` | RID/handle、命令缓冲、按材质/纹理合批 | 3 h |
| P3 对象/场景/资源 | 对象怎么注册？引用计数怎么用？场景怎么序列化？ | `core/object/object.*`、`ref_counted.*`、`class_db.*`、`core/variant/variant.h`、`core/io/resource*`、`scene/main/node.*`、`scene_tree.*`、`register_*_types.cpp` | 注册表 + 通知 + 引用计数 + 资源缓存 | 8–10 h |
| P4 3D 渲染 | 一个 pass 怎么组织？场景怎么变成 draw call？ | `servers/rendering/renderer_rd/`（挑一个 pass）、`renderer_scene_cull.*`、`servers/rendering/rendering_device.h` | pass 划分、资源生命周期、culling 与 draw 的边界 | 6–8 h |
| P5 物理/动画 | 服务器接口怎么设计？固定步长怎么接？动画怎么混合？ | `servers/physics_3d/`、`modules/godot_physics_3d/` 或 `modules/jolt_physics/`、`scene/3d/physics/`、`scene/animation/animation_mixer.*` | 接口/后端分离、固定步长、混合树结构 | 6–8 h |
| P6 脚本/编辑器 | 脚本编译流水线？编辑器怎么组织？资源怎么导入？ | `modules/gdscript/`、`editor/editor_node.*`、`editor/plugins/editor_plugin.*`、`editor/import/` | tokenizer→parser→analyzer→compiler→VM；工具分层 | 6–8 h |
| P7 生产化 | 多线程/新后端怎么接？ | `core/os/worker_thread_pool.*`、`core/templates/safe_refcount.h`、`drivers/vulkan/rendering_device_driver_vulkan.*` | 任务调度、线程安全、后端抽象 | 按需 |

**总计约 30–40 小时**，分散在 9–12 个月里。

---

## 2. 每次阅读的固定流程（90 分钟）

### 2.1 写问题卡片

开始前只写一句话，例如：

> “`CanvasItem::queue_redraw()` 之后，一条绘制命令到底在哪一帧、由谁提交给 GPU？”

没有具体问题就不打开源码。

### 2.2 找入口，不找全部

```bash
# 找类/函数
rg -n "class SceneTree" scene/main
rg -n "queue_redraw" scene/main/canvas_item.cpp
rg -n "canvas_item_add_" servers/rendering scene/main | head

# 找注册
rg -n "register_class<" core/register_core_types.cpp | head
```

优先读：

1. 类的 `.h`：公开接口、注释、成员不变量；
2. `register_*_types.cpp`：这个模块有哪些类、注册顺序；
3. 入口函数的 `.cpp`：先看前 50 行和调用点。

### 2.3 画调用链

用纸或 Excalidraw，画成：

```
用户 API
  → 场景层
    → 服务器接口（RID）
      → 后端实现
        → 驱动/GPU
```

在每一层标出：**谁拥有对象、谁负责释放、跨线程吗、失败怎么处理**。
这四件事比函数名重要。

### 2.4 用 gdb 验证一次

不要只靠读。跑一个最小项目，在关键点下断点：

```gdb
break SceneTree::process
break SceneTree::physics_process
break Node::_notification
break RenderingServerDefault::draw
break ResourceLoader::load
break GDScriptFunction::call
```

看到真实调用栈后，修正你画的链。

### 2.5 写 1 页 ADR

固定五段：

```markdown
# ADR: <主题>
## 问题
## Godot 的方案（调用链 + 关键数据结构）
## 代价 / 约束（为什么它必须这样）
## 我的决定（采用 / 简化 / 不采用）
## 我的实验（文件 + 结果）
```

放在 `docs/adr/` 或 `docs/notes/godot-<topic>.md`。

### 2.6 当天写 50–150 行实验

例如读完 `Object/RefCounted`，就在 `sandbox` 写一个最小 `Object` + `Ref<T>` + 类型注册表；
读完 `CanvasItem` 的合批，就给自己的 `SpriteBatch` 加一个排序键。
**不写实验的阅读，视为没读。**

---

## 3. 环境与工具

### 3.1 固定版本

```bash
cd ~/Documents/Workspace/Godot/godot
git describe --tags          # 4.7-stable-731
```

不要在阅读期间 `git pull`。需要新版本时，另开 worktree。

### 3.2 生成编译数据库（clangd 跳转）

```bash
# 只需生成一次；增量构建时不会自动更新
scons platform=linuxbsd target=editor dev_build=yes tests=yes \
      compiledb=yes module_mono_enabled=no -j"$(nproc)"
```

没有 `compile_commands.json` 时，clangd 的“跳转到定义”会退化，阅读效率差很多。

### 3.3 构建与运行

```bash
# 已有构建可复用；只有改 C++ 才需要重编
scons platform=linuxbsd target=editor tests=yes module_mono_enabled=no -j"$(nproc)"

# 跑最小项目
./bin/godot.linuxbsd.editor.x86_64 --path /tmp/opencode/minimal

# 无头跑测试
./bin/godot.linuxbsd.editor.x86_64 --headless --test --test-case="*MyNode*"
```

### 3.4 调试

```bash
gdb --args ./bin/godot.linuxbsd.editor.x86_64 --path /tmp/opencode/minimal
```

常用：

```gdb
break Main::iteration
break SceneTree::process
break Node::_notification
break CanvasItem::queue_redraw
break RenderingServerDefault::draw
break ResourceLoader::load
```

如果只想看某一帧：在 `Main::iteration` 命中后 `finish`，再单步进入你关心的调用。

### 3.5 搜索习惯

- 用 `rg` 而不是 IDE 全局搜索；
- 先搜“注册”和“通知”，再搜实现；
- 行号会随版本漂移，笔记里写**函数名 + 文件路径**，不要只写行号；
- 看提交历史：`git log --follow -p scene/main/node.cpp`，重点看 PR 描述和 review 讨论，那里有“为什么”。

---

## 4. 六条最小调用链（每条一次 session）

> 以下路径均基于本机 4.7 源码；函数名稳定，行号不要照抄。

### 4.1 启动链

```
platform/linuxbsd/godot_linuxbsd.cpp: main()
  → Main::setup()
  → Main::setup2()
  → Main::start()
  → OS::run()
  → Main::iteration()   (每帧)
  → Main::cleanup()
```

**问题**：平台层、`Main`、`OS` 各负责什么？初始化顺序为什么是这样？
**只看**：`main/main.cpp` 的 `setup/setup2/start/iteration/cleanup` 五个函数，以及 `platform/linuxbsd/os_linuxbsd.cpp` 的 `run()`。
**跳过**：窗口创建、Vulkan 初始化、编辑器启动分支。

### 4.2 帧循环

```
Main::iteration()
 ├─ 固定步长物理循环 × N
 │   ├─ PhysicsServer3D::sync() / flush_queries()
 │   ├─ SceneTree::physics_process()
 │   └─ PhysicsServer2D::sync() / flush_queries()
 ├─ SceneTree::process()
 │   ├─ process_frame 信号
 │   ├─ 节点 _process
 │   ├─ timers / tweens
 │   └─ 删除队列
 ├─ NavigationServer::process()
 ├─ RenderingServer::sync()
 ├─ RenderingServer::draw()
 └─ AudioServer::update()
```

**问题**：为什么物理要固定步长、渲染要可变步长？一帧内物理可能跑几次？
**对照自己的 P1**：你的 accumulator 和它的循环差在哪？

### 4.3 节点通知

```
SceneTree::_process()
  → Node::notification(NOTIFICATION_PROCESS)
  → Node::_notification()          scene/main/node.cpp
  → GDVIRTUAL_CALL(_process, delta)
  → GDScript _process(delta)
```

**问题**：`_process` 和 `_physics_process` 的调用点分别在哪？`_ready` 的子先父后是怎么保证的？
**只看**：`node.cpp` 的 `_notification`、`_propagate_ready`、`_propagate_process`；`scene_tree.cpp` 的 `process`/`physics_process`。
**带走**：通知链 + 遍历顺序 + 延迟删除队列。

### 4.4 绘制

```
CanvasItem::queue_redraw()
  → NOTIFICATION_DRAW
  → 用户 _draw()
  → RenderingServer::canvas_item_add_*()
  → RendererViewport / RendererCanvasCull
  → RendererCanvasRenderRD
  → RenderingDevice（Vulkan/GLES3/D3D12/Metal）
```

**问题**：`_draw()` 里的命令是立刻提交 GPU，还是先存起来？一帧内什么时候真正提交？
**只看**：`canvas_item.cpp` 的 `queue_redraw`/`NOTIFICATION_DRAW`，`renderer_canvas_cull.*` 的 `canvas_item_add_*` 和排序/合批，`renderer_canvas_render_rd.*` 的 draw 入口。
**跳过**：shader 源码、RD 的 Vulkan 细节。

### 4.5 资源与场景

```
ResourceLoader::load(path)
  → ResourceFormatLoader（text/binary/图片/模型）
  → ResourceCache
  → Resource::set_path()

PackedScene::instantiate()
  → 反序列化节点树
  → Node::_set_name/_set_parent
  → 进入场景树 → _ready
```

**问题**：资源缓存按什么 key？引用计数什么时候减？循环引用怎么办？`.tscn` 的节点属性怎么恢复？
**只看**：`core/io/resource_loader.*` 的 `load`/`_load`、`core/io/resource.*`、`scene/resources/packed_scene.cpp` 的 `instantiate`。
**跳过**：每一种格式的完整解析器，只挑 text 格式看一遍。

### 4.6 物理与角色

```
CharacterBody2D::move_and_slide()
  → PhysicsServer2D::body_test_motion / body_set_state
  → GodotPhysicsServer2D
  → GodotStep2D
  → BroadPhase（BVH）
  → CollisionSolver2D
```

**问题**：`move_and_slide` 为什么要迭代多次？地面检测和斜坡处理在哪？固定步长下 delta 从哪来？
**只看**：`scene/2d/physics/character_body_2d.cpp` 的 `move_and_slide` + `_move_and_slide_grounded`；`modules/godot_physics_2d/` 的 step/solver 入口。
**跳过**：Jolt 和 GodotPhysics 的完整实现，二选一即可。

---

## 5. 读什么、不读什么

### 5.1 第一轮必读（10–15 个文件）

| 文件 | 看什么 |
|---|---|
| `core/object/object.h` | 生命周期、信号、属性、脚本、通知 |
| `core/object/ref_counted.h` | 引用计数、`Ref<T>` |
| `core/object/class_db.h` | 类注册、方法/属性/信号绑定 |
| `core/variant/variant.h` | 脚本可见类型的 tagged union（只看声明） |
| `core/io/resource.h` | `Resource` = `RefCounted` + 路径 + 缓存 |
| `core/io/resource_loader.h` | 加载入口与格式扩展 |
| `core/os/main_loop.h` | `process` / `physics_process` 抽象 |
| `scene/main/node.h` | 节点生命周期、通知、树操作 |
| `scene/main/scene_tree.h` | 帧循环、group、timer、删除队列 |
| `scene/main/canvas_item.cpp` | `queue_redraw` → `NOTIFICATION_DRAW` |
| `servers/rendering/rendering_server.h` | 服务器接口 + RID（先看 canvas） |
| `servers/physics_2d/physics_server_2d.h` | 物理服务器接口 |
| `core/register_core_types.cpp` | core 模块的类目录 |
| `servers/register_server_types.cpp` | 服务器类目录 |
| `scene/register_scene_types.cpp` | 场景类目录 |

### 5.2 第一轮跳过

- `thirdparty/`
- `*.gen.*`（生成代码）
- `platform/*` 的平台细节（只读 `os_linuxbsd.cpp` 的 `run`）
- `renderer_rd/shaders/`
- `modules/mono/`（除非做 C#）
- `editor/` 的大部分（P6 再看）
- `tests/`（除非你要提 PR）

### 5.3 按方向选读

| 方向 | 路径 |
|---|---|
| 2D/3D 场景 | `scene/2d/`、`scene/3d/` |
| GUI | `scene/gui/control.*`、`scene/gui/`、`scene/theme/` |
| 渲染 | `servers/rendering/renderer_viewport.*`、`renderer_canvas_cull.*`、`renderer_rd/` |
| 物理 | `modules/godot_physics_2d/`、`modules/godot_physics_3d/`、`modules/jolt_physics/` |
| 脚本 | `modules/gdscript/`、`core/extension/`、`modules/mono/` |
| 编辑器 | `editor/editor_node.*`、`editor/plugins/editor_plugin.*`、`editor/import/` |

---

## 6. 反模式

1. **从 `main.cpp` 线性读到结尾**：读到渲染器就放弃了。
2. **追求“读完”**：进度按“解决的问题数”算，不按文件数算。
3. **读 master**：今天读的明天就变了；固定 tag。
4. **抄 `GDCLASS`/`ClassDB`/`Variant`/自定义容器**：它们是 Godot 的约束产物，不是通用最佳实践。
5. **把编辑器架构当运行时架构**：Godot 大量代码为编辑器服务；你的小引擎不需要。
6. **把 Godot 当性能标杆**：它的抽象目标是功能/可扩展，不是极致性能。
7. **只读不写**：没有 50–150 行实验的 session 视为无效。
8. **在自研引擎还没有对应子系统时读大模块**：没有锚点，记不住。
9. **用 Godot 的命名/宏污染自己的代码**：可以借鉴思想，不要复制风格。
10. **把“读源码”当成“做引擎”**：读 10 小时不如写 2 小时代码 + 读 1 小时对照。

---

## 7. Godot → 自研引擎对照表

| Godot 概念 | 你的最小实现 | 带走什么 | 不带走什么 |
|---|---|---|---|
| `Object` / `RefCounted` | `Object` + 侵入式 `Ref<T>` | 生命周期钩子、引用计数 | `ClassDB` 全套反射、`memnew` 宏 |
| `Node` / `SceneTree` | `Node` + `World` | 父子关系、通知顺序、延迟删除 | 巨型继承树、编辑器耦合 |
| `RID` | `Handle<T>` + 句柄表 | 句柄间接层、显式释放 | 所有资源都走 RID |
| `ClassDB` | `TypeRegistry` | 按名字创建、属性枚举 | 方法绑定宏、Variant 调用 |
| `Variant` | `std::variant` 或 tagged union | 脚本边界统一类型 | 全引擎都用 Variant |
| `ResourceLoader` | `AssetManager` | 路径缓存、引用计数、异步占位 | 格式插件体系 |
| `RenderingServer` | `RenderDevice` / 命令队列 | 接口与后端分离、合批边界 | RID 全量复制 |
| `PhysicsServer` | `PhysicsWorld` | 接口/后端分离、固定步长 | 多物理引擎后端 |
| `MainLoop` | `Application` 生命周期 | 初始化/更新/渲染/关闭 | 编辑器模式分支 |
| `WorkerThreadPool` | `ThreadPool` + job | 任务粒度、主线程回传 | 全引擎任务化 |
| `EditorPlugin` / `GDExtension` | 不需要 | 工具与运行时分离 | 插件 ABI 体系 |

---

## 8. 第一轮排期（穿插在自研阶段里）

| 时间 | Session | 产出 |
|---|---|---|
| P1 第 2 周 | 启动 + 帧循环 | `docs/notes/godot-boot.md` + 自己的主循环对照 |
| P2 第 3 周 | 绘制链 | `docs/notes/godot-draw.md` + SpriteBatch 合批实验 |
| P3 第 2 周 | Object/RefCounted/Resource | `docs/notes/godot-object.md` + 最小 `Ref<T>` |
| P3 第 4 周 | Node/SceneTree/资源加载 | `docs/notes/godot-scene.md` + 场景 JSON 序列化 |
| P4 第 4 周 | 一个 render pass | `docs/notes/godot-render-pass.md` + 自己的 pass 顺序图 |
| P5 第 4 周 | 物理/角色/动画 | `docs/notes/godot-physics.md` + 角色控制器对照 |
| P6 第 2 周 | GDScript 流水线 | `docs/notes/godot-gdscript.md` + 最小表达式 VM |
| P6 第 5 周 | 编辑器/导入 | `docs/notes/godot-editor.md` + ImGui 编辑器草图 |

---

## 9. 已有 `ENGINE_LEARNING_PATH.md` 怎么用

那份文档的优点：

- 分层判断（`platform → main → editor → scene → servers → modules → core`）是对的；
- 四条 `register_*_types.cpp` 入口很实用；
- 六条调用链和 gdb 断点清单可以直接复用；
- “二次开发选型”表对“改 Godot”很有价值。

需要注意：

- 它是**Godot 二次开发/架构地图**，不是“从零造引擎”的课程；30 天路线密度过高，容易变成“读过”。
- 里面的行号会随版本漂移，用函数名 + `rg` 定位。
- `modules/myengine` 的实验已经完成，说明“注册 → Inspector → 资源 → 插件”这条链你已经走过；不必重复，把时间投到自研引擎的对应实现上。
- 建议把它当**索引**：本指南第 1 节的每个阶段，去那份文档里找对应章节，而不是按它的 30 天表执行。

---

## 10. 一个决策规则

- 如果你的时间 80% 花在**做游戏内容**：用 Godot，读文档和 GDScript，不必读 C++ 源码。
- 如果你的时间 80% 花在**造系统**：写自己的引擎，Godot 只做对照。
- 两条线不要同时全速跑。建议比例：自研引擎 70%，Godot 游戏/源码 30%，按阶段调整。

---

## 11. 最终验收清单

- [ ] 能不看源码画出启动链和帧循环。
- [ ] 能解释 `Object` / `RefCounted` / `Resource` 的所有权差异。
- [ ] 能解释 `GDREGISTER_CLASS` / `GDCLASS` / `_bind_methods` 各自解决什么问题。
- [ ] 能追踪 `_process` 从 `SceneTree` 到 GDScript。
- [ ] 能追踪 `_draw` 到 `RenderingServer` 再到后端。
- [ ] 能解释固定步长物理与 `_process` 的区别。
- [ ] 能写出编辑器可见的 C++ 节点（已在 `modules/myengine` 完成）。
- [ ] 能写最小 GDExtension 或 EditorPlugin。
- [ ] 在自己的引擎里实现了对应的简化版（Ref、场景树、SpriteBatch、资源缓存、角色控制器）。
