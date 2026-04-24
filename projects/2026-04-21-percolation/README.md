# 🦋 蝴蝶效应 · 渗透网络
## Percolation Network — A Single Grain Can Collapse an Empire

> **"在渗流阈值处，整个网络在一粒沙子的重量下崩溃。"**
> *At the percolation threshold, the entire network collapses under the weight of a single grain.*

### 🎯 核心思想

**什么是渗透（Percolation）？**
把一堆沙子一粒粒倒在桌面上。当沙子少时，每粒各自为战；达到某个临界点后，沙粒突然连成一片，形成一条贯穿桌面的"桥梁"。

这就是**相变（Phase Transition）**——从离散到连续，从沉默到爆发。

**蝴蝶效应的物理版本：**
- 随机图上，边的存在概率为 p
- 当 p < p_c（临界概率）时，网络碎片化
- 当 p > p_c 时，连通分量突然涌现
- **在临界点，一粒沙子的注入 = 整个网络的激活**

### 🔬 科学原理

**Erdős–Rényi 随机图 G(N, p)**
- N 个节点，每条边独立以概率 p 存在
- 2D 网格渗流阈值 ≈ 0.35（四邻居）
- 无标度网络渗流阈值 ≈ 0（ hub 节点主导）

**连锁反应动力学：**
```
活跃节点 → 激活邻居 → 邻居激活邻居 → ……
```

**关键洞察：**
- 亚临界态：局域故障不影响整体
- 超临界态：单点故障引发全局崩溃
- 临界态：幂律分布的连锁反应规模

### 🖥️ 交互

| 操作 | 功能 |
|------|------|
| 🖱️ 点击节点 | 投入"那一粒沙子"，触发连锁反应 |
| 空格 | 步进式重放连锁反应 |
| R | 重新生成随机网络 |
| C | 切换逾渗曲线 |
| Esc | 重置 |

### 📐 技术架构

- **语言：** C++17
- **渲染：** SDL2（2D 像素级绘制）
- **并行：** OpenMP（网络生成加速）
- **算法：** BFS 连锁反应模拟 + Erdős–Rényi G(N,p)

### 🧬 编译

```bash
g++ -std=c++17 -O2 -fopenmp -o percolation main.cpp -lSDL2 -lm -lSDL2main
# 或 (macOS)
clang++ -std=c++17 -O2 -o percolation main.cpp -framework SDL2 -lm
```

### 🪨 蝴蝶效应类比

| 物理世界 | 网络世界 | 真实事件 |
|----------|----------|----------|
| 沙堆 | G(N,p) 随机图 | 2003 美加大停电 |
| 沙粒 | 单节点失效 | 一粒沙子 |
| 崩塌 | 全网激活 | 大规模停电 |
| 临界态 | p ≈ p_c | 关键基础设施过载 |

### 📚 参考文献

- Erdős, P., & Rényi, A. (1959). On random graphs. *Publicationes Mathematicae*.
- Broadbent, S., & Hammersley, J. (1957). Percolation processes. *Mathematical Proceedings*.
- Newman, M. (2010). *Networks: An Introduction*.

---

🦋 *一行代码的蝴蝶翅膀，可能扇出一场龙卷风。*
