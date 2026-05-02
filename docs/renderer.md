# 离线渲染器（anybody_render）

基于 YAML 脚本将模拟渲染为 MP4 视频。功能：
- 主序星颜色（质量 → 有效温度 → 黑体 RGB）
- 关键帧相机动画，支持天体跟踪与偏移
- 临边昏暗与光晕效果
- **实验性**：近距离时程序化星面纹理（simplex 噪声）
- 碰撞后天体名称跟踪（融合/碎裂）
- 完全可配置的输出（分辨率、帧率、编码器、码率）

## 用法

```bash
./anybody_render script.yaml
```

## YAML 脚本格式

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

### 字段说明

| 字段 | 类型 | 必填 | 说明 |
|---|---|---|---|
| `output.file` | string | 是 | 输出 MP4 文件路径 |
| `output.width` | int | 是 | 视频宽度（像素） |
| `output.height` | int | 是 | 视频高度（像素） |
| `output.fps` | int | 是 | 帧率 |
| `output.codec` | string | 否 | 编码器，默认 `libx264` |
| `output.bitrate` | string | 否 | 码率，默认 `5M` |
| `simulation.dt` | float | 是 | 时间步长（年） |
| `simulation.substeps` | int | 是 | 每帧子步数 |
| `simulation.duration` | float | 是 | 模拟总时长（年） |
| `bodies[].name` | string | 否 | 天体名称 |
| `bodies[].mass` | float | 是 | 质量（M☉） |
| `bodies[].position` | [x,y,z] | 是 | 初始位置（AU） |
| `bodies[].velocity` | [x,y,z] | 否 | 初始速度（AU/yr），默认 [0,0,0] |
| `fragment_names` | map | 否 | 碰撞碎裂后自定义碎片名称 |
| `camera.fov` | float | 否 | 视场角，默认 60.0 |
| `camera.interpolation` | string | 否 | `linear` 或 `smoothstep`，默认 `smoothstep` |

## 锁定跟踪（lock）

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

## 相机天体引用

- `position` 和 `look_at` 可以是：
  - 绝对坐标：`[x, y, z]`
  - 天体引用加偏移：`{ ref: "名称", offset: [dx, dy, dz] }`
- `offset` 可选（默认 `[0, 0, 0]`）
- 天体位置逐帧解析，因此相机会跟踪移动的恒星
- 引用被碰撞摧毁的天体会**抛出错误并停止渲染**

## 碰撞名称跟踪

| 事件 | 命名规则 |
|---|---|
| 融合 | 合并体继承较重参与者的名称 |
| 碎裂 | 自动命名为 `名称-1`、`名称-2`（或在脚本中用 `fragment_names` 指定） |

## 恒星颜色

质量通过主序 HR 图映射到有效温度，再通过 Tanner Helland 黑体近似映射到 RGB：

| 质量（M☉） | 光谱型 | 温度 | 颜色 |
|---|---|---|---|
| < 0.3 | M | ~3000 K | 红橙色 |
| 0.3–0.8 | K | ~4000 K | 橙色 |
| 0.8–1.0 | G | ~5800 K | 黄白色 |
| 1.0–1.5 | F | ~6800 K | 白色 |
| 1.5–3.0 | A/B | ~10000 K | 蓝白色 |
| > 3.0 | O | ~30000 K | 蓝色 |

## 渲染器架构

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
