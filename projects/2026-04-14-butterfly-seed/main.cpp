// butterfly-seed: 蝴蝶效应 — 一粒沙里的宇宙
// 2026-04-14
// C++ + POSIX + math
// 一行初始条件的差异，如何撕裂两个平行宇宙

#include <iostream>
#include <iomanip>
#include <cmath>
#include <cstdint>
#include <chrono>
#include <vector>
#include <sstream>

// ── 核心：Logistic Map（最简混沌系统）───────────────────────
// x_{n+1} = r * x_n * (1 - x_n)
// 当 r≈3.999 时，系统进入混沌
// 初始值仅差 0.000001，若干次迭代后轨迹完全分叉
// 这就是"蝴蝶效应"的数学本质
// ─────────────────────────────────────────────────────────
static inline double lmap(double x, double r) {
    return r * x * (1.0 - x);
}

// 打印一条轨迹，固定宽度右对齐显示当前值
void print_traj(double x0, double r, int steps, const std::string& label) {
    double x = x0;
    std::cout << "│ " << std::left << std::setw(14) << label << " ";
    for (int i = 0; i < steps; ++i) {
        // 每10步打印一次数值，展示发散过程
        if (i % 10 == 9) {
            std::cout << std::fixed << std::setprecision(6) << std::setw(10) << x << " ";
            if (i != steps - 1) std::cout << "│ ";
        }
        x = lmap(x, r);
    }
    std::cout << "│\n";
}

// 分离度：两条轨迹的欧氏距离
double divergence(double a, double b) {
    return std::abs(a - b);
}

int main() {
    using namespace std::chrono;

    // ── 1. 读取真实纳秒时间作为种子 ──────────────────────────
    auto now = high_resolution_clock::now().time_since_epoch();
    int64_t ns = duration_cast<nanoseconds>(now).count();

    // 取最低 20 位作为混沌种子（变化剧烈）
    uint64_t seed = ns & ((1ULL << 20) - 1);
    double x0_base = 0.1 + (seed % 1000000) / 1e6 * 0.8;  // 0.1~0.9

    // ── 2. 两条轨迹：仅相差 0.000001 ──────────────────────────
    const double r = 3.999;  // 混沌参数
    const int STEPS = 50;    // 迭代次数

    double traj_a = x0_base;          // 宇宙 A
    double traj_b = x0_base + 1e-6;   // 宇宙 B（差了一百万分之一）

    std::ostringstream hdr;
    hdr << "🦋 Butterfly Seed: ns=" << ns
        << " | base=" << std::fixed << std::setprecision(9) << x0_base
        << " | diff=0.000001";

    // ═══════════════════════════════════════════════════════
    //  ASCII 可视化输出
    // ═══════════════════════════════════════════════════════
    std::cout << "\n"
              << "╔═══════════════════════════════════════════════════════════════════╗\n"
              << "║          🦋 BUTTERFLY SEED — 蝴蝶效应混沌种子生成器              ║\n"
              << "╠═══════════════════════════════════════════════════════════════════╣\n"
              << "║  原理: Logistic Map  x_{n+1}=3.999*x_n*(1-x_n)                    ║\n"
              << "║        r=3.999 时系统处于混沌状态                                ║\n"
              << "║        初始值仅差 0.000001，若干次迭代后轨迹完全分叉            ║\n"
              << "╚═══════════════════════════════════════════════════════════════════╝\n"
              << "\n  种子信息:\n"
              << "  ├─ 当前纳秒: " << ns << "\n"
              << "  ├─ 混沌种子: " << seed << "\n"
              << "  ├─ 宇宙A起点: " << std::fixed << std::setprecision(9) << x0_base << "\n"
              << "  ├─ 宇宙B起点: " << x0_base + 1e-6 << "\n"
              << "  └─ 初始差值: 0.000001 (一百万分之一)\n\n";

    std::cout << "  迭代轨迹对比（每10步采样）:\n";
    std::cout << "  ┌─────────────────┬──────────┬──────────┬──────────┬──────────┬──────────┐\n";
    std::cout << "  │ Step            │   10     │   20     │   30     │   40     │   50     │\n";
    std::cout << "  ├─────────────────┼──────────┼──────────┼──────────┼──────────┼──────────┤\n";

    // 打印轨迹头部
    traj_a = x0_base;
    traj_b = x0_base + 1e-6;

    std::cout << "  │ 宇宙A ";
    double xa = x0_base, xb = x0_base + 1e-6;
    for (int i = 0; i < STEPS; ++i) {
        if (i % 10 == 9) {
            std::cout << " │ " << std::fixed << std::setprecision(6) << std::setw(8) << xa;
            xa = lmap(xa, r);
        } else {
            xa = lmap(xa, r);
        }
    }
    std::cout << " │\n";

    std::cout << "  │ 宇宙B ";
    xb = x0_base + 1e-6;
    for (int i = 0; i < STEPS; ++i) {
        if (i % 10 == 9) {
            std::cout << " │ " << std::fixed << std::setprecision(6) << std::setw(8) << xb;
            xb = lmap(xb, r);
        } else {
            xb = lmap(xb, r);
        }
    }
    std::cout << " │\n";

    std::cout << "  ├─────────────────┼──────────┼──────────┼──────────┼──────────┼──────────┤\n";
    std::cout << "  │ 分离度 ";
    xa = x0_base; xb = x0_base + 1e-6;
    double div;
    for (int i = 0; i < STEPS; ++i) {
        if (i % 10 == 9) {
            div = divergence(xa, xb);
            std::cout << " │ " << std::fixed << std::setprecision(6) << std::setw(8) << div;
            xa = lmap(xa, r);
            xb = lmap(xb, r);
        } else {
            xa = lmap(xa, r);
            xb = lmap(xb, r);
        }
    }
    std::cout << " │\n";
    std::cout << "  └─────────────────┴──────────┴──────────┴──────────┴──────────┴──────────┘\n";

    // 最终分离度
    xa = x0_base; xb = x0_base + 1e-6;
    for (int i = 0; i < STEPS; ++i) {
        xa = lmap(xa, r);
        xb = lmap(xb, r);
    }
    div = divergence(xa, xb);

    std::cout << "\n  🌪️  蝴蝶效应结论:\n";
    std::cout << "  ├─ 初始差值:   0.000001 (一百万分之一)\n";
    std::cout << "  ├─ 50步后分离: " << std::fixed << std::setprecision(6) << div << "\n";
    if (div > 0.1) {
        std::cout << "  └─ 结论:       💥 轨迹已完全分叉 — 一粒沙里的宇宙已分道扬镳\n";
    } else {
        std::cout << "  └─ 结论:       ⚠️  尚未充分发散（r值需调整）\n";
    }

    // ── 3. 散度估算 ───────────────────────────────────────────
    // Lyapunov exponent ≈ ln(3.999) ≈ 1.386 > 0 确认混沌
    double lyapunov = std::log(r);
    std::cout << "\n  📐 李雅普诺夫指数: λ ≈ ln(" << r << ") = " << std::setprecision(6) << lyapunov << "\n";
    std::cout << "  ├─ λ > 0  → 系统混沌，相邻轨迹指数级发散\n";
    std::cout << "  └─ 发散时间尺度: ~ " << std::fixed << std::setprecision(1)
              << (lyapunov > 0 ? 1.0 / lyapunov : 0) << " 步（e-foldings）\n";

    // ── 4. 结论语 ─────────────────────────────────────────────
    std::cout << "\n  🦋 蝴蝶语:\n";
    std::cout << "  \"北京的一只蝴蝶扇动翅膀，纽约的一场风暴由此而生。\"" << "\n";
    std::cout << "  你的纳秒时间戳: " << ns << "\n";
    std::cout << "  这一秒的随机性，足以撕裂两个宇宙。\n\n";

    return 0;
}
