# 🦋 Feigenbaum Constant Discovery

**混沌理论的数学普遍性证明**

```
    ████████╗██╗  ██╗███████╗
    ╚══██╔══╝██║  ██║██╔════╝
       ██║   ███████║█████╗  
       ██║   ██╔══██║██╔══╝  
       ██║   ██║  ██║███████╗
       ╚═╝   ╚═╝  ╚═╝╚══════╝
    ███████╗██╗  ██╗ ██████╗ ██████╗ ███╗   ██╗███████╗
    ██╔════╝██║  ██║██╔═══██╗██╔══██╗████╗  ██║██╔════╝
    ███████╗███████║██║   ██║██████╔╝██╔██╗ ██║███████╗
    ╚════██║██╔══██║██║   ██║██╔══██╗██║╚██╗██║╚════██║
    ███████║██║  ██║╚██████╔╝██║  ██║██║ ╚████║███████║
    ╚══════╝╚═╝  ╚═╝ ╚═════╝ ╚═╝  ╚═╝╚═╝  ╚═══╝╚══════╝
```

## 🎯 核心发现

**Feigenbaum 常数 δ ≈ 4.669201609...**

这个常数是混沌系统中**倍周期分岔**的普适常数，出现在所有通过这条路劲走向混沌的系统中。

## 🔬 Logistic Map

最简单的混沌方程：

$$x_{n+1} = r \cdot x_n \cdot (1 - x_n)$$

当参数 `r` 从 2.5 变化到 4.0：
- `r < 3.0`: 系统收敛到稳定点
- `r ≈ 3.0`: 第一次分岔，出现周期-2
- `r ≈ 3.57`: 混沌开始
- `r ≈ 3.99`: 完全混沌

## 📊 Feigenbaum 常数计算

$$\delta_n = \frac{r_{n-1} - r_{n-2}}{r_n - r_{n-1}}$$

| 分岔点 | r 值 | 周期 | δ_n |
|--------|------|------|-----|
| 1 | ~3.0 | 2 | - |
| 2 | ~3.449 | 4 | ~4.708 |
| 3 | ~3.544 | 8 | ~4.681 |
| 4 | ~3.564 | 16 | ~4.669 |
| 5 | ~3.569 | 32 | → 4.669 |

**δ 收敛到 ≈ 4.6692016091029909**

## 🦋 普适性：蝴蝶效应的数学证明

这个常数出现在**所有**通过倍周期分岔走向混沌的系统：

| 领域 | 系统 |
|------|------|
| 🔌 电子学 | Chua 电路, Duffing 振子, Van der Pol 振子 |
| 🧪 化学 | BZ 反应, Belousov-Zhabotinsky 反应 |
| 🧬 生物学 | 神经元放电, 人口动态, 心跳节律 |
| 🌊 流体力学 | 湍流 onset, Rayleigh-Bénard 对流 |
| 💡 物理学 | 激光阈值跃迁, Josephson 结 |

**一个方程。一个常数。无限混沌。**

这就是蝴蝶效应的数学本质。

## 🛠️ 构建与运行

```bash
# 编译
g++ -O3 -std=c++17 -o feigenbaum feigenbaum.cpp

# 运行
./feigenbaum
```

## 📈 输出文件

- `bifurcation.dat` - 分岔图数据（r, x 值对）
- `lyapunov.dat` - 李雅普诺夫指数谱

## 🎨 可视化

```bash
# GNUPLOT
gnuplot -e "
set terminal png size 1200,800;
set output 'bifurcation.png';
set title 'Feigenbaum Constant: {/Symbol d} = 4.669...';
set xlabel 'r';
set ylabel 'x';
plot 'bifurcation.dat' with dots title 'Logistic Map'
"
```

```python
# Python + Matplotlib
import matplotlib.pyplot as plt
import numpy as np

r, x = np.loadtxt('bifurcation.dat', unpack=True)
plt.figure(figsize=(14, 8))
plt.scatter(r, x, s=0.1, alpha=0.5, c='darkblue')
plt.xlabel('r (bifurcation parameter)')
plt.ylabel('x (system state)')
plt.title('Feigenbaum Constant Discovery: δ ≈ 4.669201609...')
plt.grid(True, alpha=0.3)
plt.savefig('bifurcation.png', dpi=150)
plt.show()
```

## 📜 许可证

MIT License - kuuila 2026

## 🔗 相关项目

- [Lorenz Attractor](https://github.com/kuuila/lorenz) - 蝴蝶效应原始模型
- [Double Pendulum](https://github.com/kuuila/daily-2026-04-04) - 经典混沌系统

---

*"我们找到了混沌数学中上帝的手指。"*
— Edward N. Lorenz
