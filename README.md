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

## 文档

- [命令行演示](docs/cli-demo.md) — 交互式 ASCII 渲染操作说明
- [离线渲染器](docs/renderer.md) — YAML 脚本编写教程、相机锁定跟踪、恒星颜色等

## 致谢

本项目依赖或参考了以下开源项目与算法：

### 项目依赖

- [FFmpeg](https://ffmpeg.org/) — 视频编码（libavcodec、libavformat、libavutil、libswscale）
- [yaml-cpp](https://github.com/jbeder/yaml-cpp) — YAML 解析
- [CMake](https://cmake.org/) — 构建系统

### 参考算法

- [Tanner Helland 黑体颜色近似](https://tannerhelland.com/2012/09/18/convert-temperature-rgb-algorithm.html) — 恒星温度到 RGB 映射
- [Stefan Gustavson Simplex Noise](https://weber.itn.liu.se/~stegu/simplexnoise/) — 3D simplex 噪声算法（星面程序化纹理）

## 许可证

[MIT](LICENSE)
