# 🦋 Hénon Map Butterfly Effect

> **"Predictability: Does the Flap of a Butterfly's Wings in Brazil Set Off a Tornado in Texas?"**
> — Edward N. Lorenz, 1972

**一只蝴蝶扇动翅膀，如何在迭代中指数级放大为彻底不同的轨迹？**

## 混沌原理

Hénon Map 是天文学家 Michel Hénon (1931-2013) 提出的二维离散混沌系统：

```
x_{n+1} = 1 - a·x_n² + y_n
y_{n+1} = b·x_n
```

当 `a = 1.4`, `b = 0.3` 时，系统处于混沌状态（最大李雅普诺夫指数 λ ≈ 0.42 > 0）。

**蝴蝶效应**：初始条件仅相差 0.00001（约等于一只蝴蝶扇动翅膀的能量），在几十次迭代后，两条轨迹彻底分离——即使系统本身是完全确定性的。

## 编译 & 运行

```bash
g++ -O3 -std=c++17 -o henon henon.cpp
./henon
```

## 输出

| 文件 | 说明 |
|------|------|
| `base.csv` | 基准轨迹数据 (x₀ = -0.6) |
| `pert.csv` | 扰动轨迹数据 (x₀ = -0.6 + 1e-5) |
| `separation.csv` | 分离度随迭代变化 |
| `plot.gp` | 吸引子 Gnuplot 渲染脚本 |
| `plot_sep.gp` | 分离度 Gnuplot 渲染脚本 |

渲染图像：
```bash
gnuplot plot.gp       # 生成 henon_butterfly.png
gnuplot plot_sep.gp    # 生成 separation.png
```

## 蝴蝶效应数据

```
初始分离: Δ₀ = 0.00001
n=10:   Δ = 0.00039    (放大 39 倍)
n=20:   Δ = 0.00235    (放大 235 倍)
n=50:   Δ = 1.461      (放大 146,000 倍)
```

## 混沌的本质

混沌不是随机，而是**决定论下的不可预测性**。Hénon 映射是完全确定性的（无任何随机数），但由于初值敏感性，长期预测不可能。

## 项目结构

```
henon.cpp        — 核心算法（~130行 C++17）
README.md        — 本文件
```
