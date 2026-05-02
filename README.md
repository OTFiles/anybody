# anybody

轻量级 C++17 三维 N 体引力模拟库，支持恒星碰撞物理，附带离线 MP4 渲染器。

## 特性

- 天文单位制下的牛顿引力（AU、M☉、yr）
- Velocity Verlet 积分器（辛积分，长期模拟能量守恒良好）
- 恒星质量-半径关系：`R = k · M^0.57`
- 确定性碰撞处理：
  - **融合**：碰撞动能 < 引力束缚能时发生
  - **碎裂**：碰撞动能 ≥ 引力束缚能时发生
  - 两种情况均守恒动量与质量；碎片质量比由能量分配决定
- 可扩展的面向对象设计——便于添加新的力类型、碰撞策略或天体属性
- 无渲染依赖——库本身为纯物理计算；可搭配任意渲染器
- **离线 MP4 渲染器**（FFmpeg C API）：YAML 脚本 → 像素级精确视频

## 构建

### 依赖

- CMake ≥ 3.14，C++17 编译器
- FFmpeg 开发库（libavcodec、libavformat、libavutil、libswscale）
- yaml-cpp
- pkg-config

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

构建产物：
- `libanybody.a` — 物理库
- `anybody_demo` — 交互式命令行演示
- `libanybody_render_lib.a` — 渲染库
- `anybody_render` — 离线 MP4 渲染器

## 库架构

```
include/anybody/
├── vector3.hpp           # 三维向量运算（点乘、叉乘、归一化等）
├── body.hpp              # CelestialBody，含质量-半径关系
├── physics_engine.hpp    # 引力计算 + Velocity Verlet 积分器
├── collision_handler.hpp # 融合 / 碎裂碰撞处理器
└── simulation.hpp        # 顶层模拟编排器
```

### 快速上手

```cpp
#include <anybody/simulation.hpp>

anybody::Simulation sim;
sim.add_body(anybody::Body(1.0, {0, 0, 0}, {0, 0.5, 0}));    // 1 M☉
sim.add_body(anybody::Body(0.5, {5, 0, 0}, {0, -0.3, 0.1})); // 0.5 M☉

double dt = 0.001; // 年
sim.step(dt);

for (const auto& body : sim.bodies()) {
    std::cout << body << "\n";
}
```

### 扩展

| 扩展点 | 方法 |
|---|---|
| 自定义力 | 修改 `PhysicsEngine::compute_accelerations()` 或子类化 |
| 碰撞策略 | 重写 `CollisionHandler` 静态方法 |
| 天体属性 | 子类化 `Body` 添加额外字段 |
| 渲染器 | 读取 `Simulation::bodies()` 后自行渲染 |

## 物理细节

### 单位制

所有计算使用天文单位：

| 物理量 | 单位 |
|---|---|
| 长度 | AU |
| 质量 | 太阳质量（M☉） |
| 时间 | 年 |
| G | 4π² AU³/(M☉·yr²) |

### 质量-半径关系

```
R = 0.05 · M^0.57   (AU)
```

系数从真实值放大，以便在模拟中清晰可见。

### 碰撞处理

1. **检测**：两天体距离 < 半径之和时发生碰撞
2. **判定准则**：
   - 碰撞动能（质心系）：`E_kin = 0.5 · μ · v_rel²`
   - 合并体束缚能：`E_bind = 3/5 · G · M_total² / R_merged`
   - `E_kin < E_bind` → **融合**（合并为一个天体，守恒动量）
   - `E_kin ≥ E_bind` → **碎裂**（分裂为碎片）
3. **碎裂细节**：
   - 质量比 `m₁/m₂ = (E_kin/E_bind - 1) + 1`，限制在 [1, 5]
   - 沿碰撞轴的弹射速度由动量与能量守恒计算
   - 所有计算均为确定性——无随机因素

## 命令行演示

演示程序生成 3 颗随机恒星，通过透视投影 ASCII 在终端中渲染。

### 操作

| 按键 | 功能 |
|---|---|
| W/A/S/D | 前/左/后/右移动 |
| Q/E | 上/下移动 |
| 方向键或 I/J/K/L | 旋转相机 |
| 空格 | 暂停 / 继续 |
| + / - | 加速 / 减速时间 |
| X 或 Ctrl+C | 退出 |

## 离线渲染器（anybody_render）

基于 YAML 脚本将模拟渲染为 MP4 视频。功能：
- 主序星颜色（质量 → 有效温度 → 黑体 RGB）
- 关键帧相机动画，支持天体跟踪与偏移
- 临边昏暗与光晕效果
- **实验性**：近距离时程序化星面纹理（simplex 噪声）
- 碰撞后天体名称跟踪（融合/碎裂）
- 完全可配置的输出（分辨率、帧率、编码器、码率）

### 用法

```bash
./anybody_render script.yaml
```

### YAML 脚本格式

```yaml
output:
  file: "output.mp4"
  width: 1920
  height: 1080
  fps: 30
  codec: "libx264"       # 可选
  bitrate: "5M"          # 可选

simulation:
  dt: 0.001
  substeps: 5
  duration: 10.0

bodies:
  - name: "Alpha"
    mass: 2.0
    position: [5.0, 0.0, 0.0]
    velocity: [0.0, 0.3, 0.1]
  - name: "Beta"
    mass: 1.0
    position: [-3.0, 2.0, 0.0]
    velocity: [0.1, -0.2, 0.0]

# 可选：碰撞后自定义碎片名称
fragment_names:
  Alpha: ["Alpha-a", "Alpha-b"]

camera:
  fov: 60.0
  interpolation: "smoothstep"  # linear | smoothstep
  keyframes:
    - time: 0.0
      position: [0, 5, -20]       # 绝对坐标
      look_at: [0, 0, 0]
    - time: 3.0
      position: { ref: "Alpha", offset: [0, 2, -5] }  # 相对于 Alpha
      look_at: { ref: "Alpha" }                         # 跟踪 Alpha
    - time: 10.0
      position: [0, 3, -25]
      look_at: [0, 0, 0]

  # 简化语法：锁定跟踪某颗恒星一段时间
  lock:
    - target: "Beta"
      start: 5.0
      end: 7.0
      offset: [1, 0, -3]         # 相机位置偏移（可选，默认 [0, 0, 0]）
```

### 锁定跟踪（lock）

`lock` 是 `keyframes` 的简化语法，用于在指定时间段内持续跟踪某颗恒星。每个 lock 项会自动生成起止两个关键帧：

```yaml
lock:
  - target: "Alpha"
    start: 3.0
    end: 5.0
    offset: [0, 2, -5]    # 相机位置相对于目标的偏移
```

等效于：

```yaml
keyframes:
  - time: 3.0
    position: { ref: "Alpha", offset: [0, 2, -5] }
    look_at: { ref: "Alpha" }
  - time: 5.0
    position: { ref: "Alpha", offset: [0, 2, -5] }
    look_at: { ref: "Alpha" }
```

- `target`：要跟踪的恒星名称（必填）
- `start`/`end`：跟踪的起止时间（必填）
- `offset`：相机位置相对于目标的偏移（可选，默认 `[0, 0, 0]`）
- `lock` 与 `keyframes` 可同时使用，会自动按时间合并排序

### 相机天体引用

- `position` 和 `look_at` 可以是：
  - 绝对坐标：`[x, y, z]`
  - 天体引用加偏移：`{ ref: "名称", offset: [dx, dy, dz] }`
- `offset` 可选（默认 `[0, 0, 0]`）
- 天体位置逐帧解析，因此相机会跟踪移动的恒星
- 引用被碰撞摧毁的天体会**抛出错误并停止渲染**

### 碰撞名称跟踪

| 事件 | 命名规则 |
|---|---|
| 融合 | 合并体继承较重参与者的名称 |
| 碎裂 | 自动命名为 `名称-1`、`名称-2`（或在脚本中用 `fragment_names` 指定） |

### 恒星颜色

质量通过主序 HR 图映射到有效温度，再通过 Tanner Helland 黑体近似映射到 RGB：

| 质量（M☉） | 光谱型 | 温度 | 颜色 |
|---|---|---|---|
| < 0.3 | M | ~3000 K | 红橙色 |
| 0.3–0.8 | K | ~4000 K | 橙色 |
| 0.8–1.0 | G | ~5800 K | 黄白色 |
| 1.0–1.5 | F | ~6800 K | 白色 |
| 1.5–3.0 | A/B | ~10000 K | 蓝白色 |
| > 3.0 | O | ~30000 K | 蓝色 |

### 渲染器架构

```
render/include/anybody/render/
├── scene_config.hpp    # YAML 脚本解析器
├── camera.hpp          # 关键帧相机，支持天体引用跟踪
├── star_color.hpp      # 质量 → 温度 → RGB 映射
├── star_surface.hpp    # 程序化恒星表面纹理（实验性）
├── pixel_renderer.hpp  # RGBA 帧缓冲 + 深度缓冲渲染器
├── video_encoder.hpp   # FFmpeg C API 封装
└── body_tracker.hpp    # 碰撞后天体名称跟踪
```

## 许可证

MIT
