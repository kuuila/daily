# 🦋 Mandelbrot Set — Infinite Refinement at the Edge of Chaos

> **"A single pixel shift at the boundary changes everything."**

## 蝴蝶效应哲学

Mandelbrot 集合是蝴蝶效应在复数域最完美的化身。

- **边界即混沌**：集合的边界无限复杂，没有两个边界点有相同的邻域结构
- **无限放大**：每放大一次，都能发现全新的自相似结构——像宇宙中的宇宙
- **初始条件敏感**：在边界上移动 0.0000001，逃逸时间可能完全不同
- **一根细丝悬万物**：著名的"针尖"（needle point at -0.1011+0.9563i）仅凭一条宽度 10⁻⁵ 的触须悬挂着无限深的海马谷

这正是Lorenz说的："**可预测性：巴西的一只蝴蝶扇动翅膀能否引发德克萨斯州的龙卷风？**"

## 核心思想

```
z_{n+1} = z_n² + c
```

对复平面上的每个点 `c`，从 `z_0 = 0` 迭代。如果模长 |z| 永远不超过 2，则 `c` 属于 Mandelbrot 集合。

**蝴蝶效应**：在边界上，初始值 c 的微小摄动 → 截然不同的逃逸路径。放大越深，细节越多，结构越脆弱。

## 运行方式

### SDL2 图形模式（推荐）
```bash
g++ -std=c++17 -O2 -fopenmp -o mandelbrot mandelbrot.cpp -lSDL2 -lm
./mandelbrot
```

### 无 SDL2？自动降级为 ASCII 艺术
```bash
g++ -std=c++17 -O2 -o mandelbrot mandelbrot.cpp -lm
./mandelbrot
```

## 操作

| 按键 | 功能 |
|------|------|
| **左键点击** | 放大 2× |
| **右键点击** | 缩小 2× |
| **Z** | 增加迭代次数 (+64) |
| **X** | 减少迭代次数 (-64) |
| **R** | 重置视图 |
| **方向键** | 平移视图 |
| **S** | 保存截图 (.bmp) |
| **A** | ASCII 预览当前区域 |
| **Q / ESC** | 退出 |

## 编译依赖

```bash
# Ubuntu / Debian
sudo apt install libsdl2-dev libomp-dev

# macOS
brew install sdl2

# 纯 C++ 版本无需 SDL2（自动降级为 ASCII）
g++ -std=c++17 -O2 -o mandelbrot mandelbrot.cpp -lm
```

## 著名坐标（值得探索）

| 地点 | 坐标 | 特点 |
|------|------|------|
| 🐴 **海马谷** | `-0.745 + 0.113i` | 最美的自相似螺旋 |
| 🪡 **针尖** | `-0.1011 + 0.9563i` | 一根细丝悬万物 |
| 🌀 **Misiurewicz 点** | `-0.1011 + 0.9563i` | 边界上的分形之最 |
| 🏔️ **主泡顶部** | `-0.16 + 1.0415i` | 无限山脊 |

## 代码架构

```
mandelbrot.cpp
├── 颜色系统 (HSB→RGB渐变)
├── escape()        — 核心迭代，逃逸时间算法
├── screen_to_complex() — 像素→复平面坐标映射
├── render()        — OpenMP并行渲染
├── palette()       — 颜色调色板（蓝→红海洋色）
├── ascii_preview() — 终端ASCII回退模式
└── main()          — SDL2事件循环
```

## 技术细节

- **并行**：OpenMP `pragma omp parallel for` — 利用所有CPU核心
- **精度**：双精度 `double`，深空 zoom（< 10⁻¹⁰）需切换 arbitrary precision
- **颜色映射**：HSB 色调 240→0（蓝→红），指数级亮度压缩
- **性能**：900×600 @ 512 iter ≈ 60-100ms（取决于CPU）
- **降级**：无 SDL2 时自动切换为 ASCII 艺术，无需重新编译

## 蝴蝶效应演示

放大 `-0.745 + 0.113i`（海马谷），你会看到：
1. 主泡边缘的螺旋触须
2. 触须上又挂着小泡
3. 小泡上又有更小的触须
4. 无限嵌套，永无止境

每放大一次，世界都不同。这是数学中的蝴蝶效应。

---

**🦋 一像素之差，宇宙之别。**
