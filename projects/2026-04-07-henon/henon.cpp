// Hénon Map Butterfly Effect — 蝴蝶效应可视化
// 初值敏感性：0.00001 扰动如何在迭代中指数级放大
// Edward Lorenz: "Predictability: Does the Flap of a Butterfly's Wings..."

#include <iostream>
#include <cmath>
#include <vector>
#include <fstream>

const double A = 1.4;   // a=1.4 时系统处于混沌状态（最大李雅普诺夫指数 > 0）
const double B = 0.3;   // 面积压缩比 0.3

inline void iterate(double& x, double& y) {
    double xn = 1.0 - A * x * x + y;
    y = B * x;
    x = xn;
}

int main() {
    using namespace std;

    // 选取位于 Hénon 吸引子内部的初始点
    // (-0.6, 0.4) 是经典参考点，落在吸引子上
    double x0_base = -0.6,  y0_base = 0.4;
    // 0.00001 扰动 — 约等于一只蝴蝶扇动一次翅膀的能量
    double x0_pert = -0.6 + 0.00001, y0_pert = 0.4;

    const int TOTAL_ITER = 100;
    const int TRANSIENT  = 5;    // 前几步不画点（等待进入吸引子）

    vector<double> bx(TOTAL_ITER), by(TOTAL_ITER);
    vector<double> px(TOTAL_ITER), py(TOTAL_ITER);
    vector<double> sep(TOTAL_ITER);

    double bx_cur = x0_base, by_cur = y0_base;
    double px_cur = x0_pert, py_cur = y0_pert;

    for (int i = 0; i < TOTAL_ITER; ++i) {
        bx[i] = bx_cur;  by[i] = by_cur;
        px[i] = px_cur;  py[i] = py_cur;

        double dx = bx_cur - px_cur;
        double dy = by_cur - py_cur;
        sep[i] = std::sqrt(dx*dx + dy*dy);

        iterate(bx_cur, by_cur);
        iterate(px_cur, py_cur);
    }

    // 写 CSV
    ofstream fbase("base.csv"), fpert("pert.csv"), fsep("separation.csv");
    for (int i = TRANSIENT; i < TOTAL_ITER; ++i) {
        fbase << i << "," << bx[i] << "," << by[i] << "\n";
        fpert << i << "," << px[i] << "," << py[i] << "\n";
        fsep  << i << "," << sep[i]  << "\n";
    }
    fbase.close(); fpert.close(); fsep.close();

    // Gnuplot 脚本
    ofstream gp("plot.gp");
    gp << "set terminal png size 1200,600 font 'DejaVu Sans,10'\n";
    gp << "set output 'henon_butterfly.png'\n";
    gp << "set title 'Hénon Map Butterfly Effect — {/Times-New-Roman:Italic Δ}x{/Times-New-Roman:Italic 0}=0.00001'\n";
    gp << "set xlabel 'x_n'\n";
    gp << "set ylabel 'y_n'\n";
    gp << "set grid\n";
    gp << "set key top right\n";
    gp << "plot 'base.csv' u 2:3 w p pt 7 ps 0.6 lc rgb 'blue' t 'Base (x_0=-0.6)', "
       << "'pert.csv' u 2:3 w p pt 7 ps 0.6 lc rgb 'red'  t 'Perturbed (x_0+1e-5)'\n";
    gp.close();

    ofstream gp2("plot_sep.gp");
    gp2 << "set terminal png size 1000,400\n";
    gp2 << "set output 'separation.png'\n";
    gp2 << "set title 'Trajectory Divergence — Butterfly Effect'\n";
    gp2 << "set xlabel 'Iteration n'\n";
    gp2 << "set ylabel 'Separation ||base_n - pert_n||'\n";
    gp2 << "set logscale y\n";
    gp2 << "set grid\n";
    gp2 << "plot 'separation.csv' u 1:2 w l lw 2 lc rgb 'purple' t 'Divergence'\n";
    gp2.close();

    // 文字报告
    cout << "\n╔══════════════════════════════════════════════════════╗\n";
    cout << "║      🦋 Hénon Map — 初值敏感性蝴蝶效应             ║\n";
    cout << "╠══════════════════════════════════════════════════════╣\n";
    cout << "║  Hénon 映射:                                        ║\n";
    cout << "║    x_{n+1} = 1 - a·x_n² + y_n   (a = " << A << ")          ║\n";
    cout << "║    y_{n+1} = b·x_n               (b = " << B << ")          ║\n";
    cout << "║  初始条件: (" << x0_base << ", " << y0_base << ")                   ║\n";
    cout << "║  扰动量:   Δx₀ = 0.00001                            ║\n";
    cout << "╠══════════════════════════════════════════════════════╣\n";
    cout << "║  分离度随迭代变化:                                   ║\n";

    int checkpoints[] = {1, 3, 5, 10, 20, 50};
    for (int s : checkpoints) {
        if (s >= TOTAL_ITER) continue;
        double d = sep[s];
        int bars = d > 0 ? min(28, (int)(log10(d + 1e-15) + 16)) : 0;
        cout << "║    n=" << s << ": Δ=";
        if (std::isnan(d) || std::isinf(d)) {
            cout << "  NaN/Inf";
        } else {
            cout.width(10);
            cout << d;
        }
        cout << "  ";
        for (int i = 0; i < bars; ++i) cout << "█";
        cout << "  ║\n";
    }

    double lyapunov = log(A * bx[0] * 2);  // 近似李雅普诺夫指数
    cout << "╠══════════════════════════════════════════════════════╣\n";
    cout << "║  混沌指标:                                           ║\n";
    cout << "║    近似李雅普诺夫指数 λ ≈ " << lyapunov << " (λ>0=混沌)    ║\n";
    cout << "║    指数放大: 初始 Δ×e^(λ·n)                           ║\n";
    cout << "║    Δ(1e-5) → Δ(1) 需要约 " << (int)(log(1e5)/lyapunov) << " 次迭代                ║\n";
    cout << "╚══════════════════════════════════════════════════════╝\n";

    cout << "\n📁 输出文件:\n";
    cout << "  base.csv       — 基准轨迹\n";
    cout << "  pert.csv       — 扰动轨迹\n";
    cout << "  separation.csv — 分离度时序\n";
    cout << "  plot.gp        — 吸引子 Gnuplot 脚本\n";
    cout << "  plot_sep.gp    — 分离度 Gnuplot 脚本\n";
    cout << "\n🦋 一只蝴蝶扇动翅膀，混沌系统将其放大为数百万倍。\n";
    cout << "\n渲染: gnuplot plot.gp && gnuplot plot_sep.gp\n";

    return 0;
}
