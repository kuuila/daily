# 🦋 Double Pendulum - Chaos Butterfly Effect Simulator

> *"Does the flap of a butterfly's wings in Brazil set off a tornado in Texas?"*
> — Edward Lorenz, 1972

A C++ implementation of the double pendulum system — the canonical example of chaotic dynamics. Two nearly identical pendulums start with a microscopic difference (0.006°), yet their trajectories diverge wildly over time.

## 🔬 What is This?

The **double pendulum** is a simple mechanical system that exhibits **deterministic chaos**:

- **Deterministic**: No random elements — same initial conditions always produce the same trajectory
- **Chaotic**: Tiny differences in initial conditions grow exponentially over time
- **Sensitive to initial conditions**: A 0.01° difference becomes a 180° difference after enough time

This is the core intuition behind the **butterfly effect** — not that small things cause big events, but that small differences become amplified until prediction becomes impossible.

## 📐 Physics

The system is governed by Lagrangian mechanics:

```
θ₁'' = f(θ₁, θ₂, θ₁', θ₂')
θ₂'' = g(θ₁, θ₂, θ₁', θ₂')
```

Integrated using **Runge-Kutta 4th order (RK4)** for numerical accuracy. Simple Euler integration would accumulate too much error to capture the chaotic divergence.

## 🚀 Build & Run

```bash
g++ -O2 -o double_pendulum double_pendulum.cpp -lm
./double_pendulum
```

Or with optimization and diagnostics:
```bash
g++ -O3 -std=c++17 -Wall -o double_pendulum double_pendulum.cpp -lm
```

## 📊 Output

- **ASCII animation**: Watch two pendulums (●●) diverge in real-time
- **CSV export**: `trajectory.csv` — full trajectory data for analysis
  - Columns: `t, x1, y1, x2, y2, theta1_diff, theta2_diff`
  - Compare how the two pendulums (with 0.0001 rad initial difference) diverge

## 📈 Key Observations

| Time | Typical Divergence |
|------|-------------------|
| t = 10s | ~0.01 rad |
| t = 30s | ~0.5 rad |
| t = 60s | ~π rad (completely different!) |

The divergence grows **exponentially** — this is the **Lyapunov exponent**, which quantifies chaos.

## 🎯 Project Structure

```
daily-2026-04-04/
├── double_pendulum.cpp   # Core simulation (~170 lines)
├── README.md             # This file
└── trajectory.csv        # Generated on run
```

## 🔗 Related Concepts

- **Lorenz Attractor**: Another famous chaotic system (strange attractor)
- **Feigenbaum Constant**: δ ≈ 4.669... (bifurcation doubling rate)
- **Sensitive Dependence**: Core property of all chaotic systems
- **Deterministic Chaos**: Random-looking behavior from deterministic rules

## 📜 License

MIT License - Chaos is free.

---

*Built with 💔 for the sensitive dependence of initial conditions.*
