// ============================================================
// 🦋 Logistic Map Bifurcation Diagram
//    蝴蝶效应 · Feigenbaum常数 · 周期倍增通向混沌
// ============================================================
// 逻辑斯蒂映射: x_{n+1} = r * x_n * (1 - x_n)
// 当 r ∈ [0,4] 时，系统从稳定点到混沌的完整演化
// 周期倍增级联: 1→2→4→8→...→∞ (混沌)
// Feigenbaum常数 δ ≈ 4.669201...
// ============================================================

#include <iostream>
#include <vector>
#include <cmath>
#include <fstream>
#include <algorithm>
#include <numeric>

// ── 配置 ──────────────────────────────────────────────────
const int   POINTS    = 400;   // r轴分辨率
const int   ITERATIONS = 500;  // 总迭代次数
const int   SKIP       = 100;   // 跳过瞬态
const int   WIDTH      = 1600;
const int   HEIGHT     = 900;

// ── ASCII 模式调色板 ───────────────────────────────────────
char palette(int k, int max_k) {
    if (k == max_k) return '#';  // 混沌态
    if (k >= 32)   return '@';
    if (k >= 16)   return '*';
    if (k >= 8)    return '+';
    if (k >= 4)    return '=';
    if (k >= 2)    return '-';
    return '.';
}

// ── 检测周期（返回周期长度，0=混沌）─────────────────────
int detect_period(double r, double x0 = 0.5, int max_check = 512) {
    double x = x0;
    std::vector<double> trajectory;

    for (int i = 0; i < ITERATIONS; ++i) {
        x = r * x * (1.0 - x);
        if (i < SKIP) continue;
        trajectory.push_back(x);
    }

    // 找最小周期
    for (int p = 1; p <= std::min((int)trajectory.size() / 2, max_check); ++p) {
        bool match = true;
        double base = trajectory[trajectory.size() - 1];
        for (int i = 0; i < p && match; ++i) {
            int idx = trajectory.size() - 1 - i;
            double expected = trajectory[idx % p];
            if (std::abs(trajectory[idx] - expected) > 1e-4) match = false;
        }
        if (match) return p;
    }
    return 0; // 混沌
}

// ── 计算分叉图数据点（简化高速版）────────────────────
std::vector<std::pair<double, double>> compute_bifurcation() {
    std::vector<std::pair<double, double>> points;
    const int RECORD = 40;

    for (int i = 0; i < POINTS; ++i) {
        double r = 2.5 + (3.5 * i) / POINTS;
        double x = 0.5;
        for (int j = 0; j < SKIP + RECORD; ++j) x = r * x * (1.0 - x);
        for (int j = 0; j < RECORD; ++j) {
            x = r * x * (1.0 - x);
            points.emplace_back(r, x);
        }
    }
    return points;
}

// ── PPM 渲染 ─────────────────────────────────────────────
void render_ppm(const std::vector<std::pair<double, double>>& points,
                const std::string& filename) {
    std::vector<unsigned char> img(WIDTH * HEIGHT * 3, 255);

    // r ∈ [2.5, 4.0], x ∈ [0, 1]
    for (const auto& [r, x] : points) {
        int px = int((r - 2.5) / 3.5 * WIDTH);
        int py = int((1.0 - x) * HEIGHT); // y轴翻转

        // 密度染色（混沌区域用暖色）
        int density = 0;
        for (const auto& p : points) {
            if (int((p.first - 2.5) / 3.5 * WIDTH) == px) density++;
        }
        float t = std::min(1.0f, float(density) / 80.0f);

        unsigned char R = static_cast<unsigned char>(std::min(255, int(20 + 180 * t)));
        unsigned char G = static_cast<unsigned char>(std::min(255, int(40 * (1 - t))));
        unsigned char B = static_cast<unsigned char>(std::min(255, int(80 + 175 * (1 - t))));

        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                int nx = px + dx, ny = py + dy;
                if (nx >= 0 && nx < WIDTH && ny >= 0 && ny < HEIGHT) {
                    int idx = (ny * WIDTH + nx) * 3;
                    img[idx]     = std::max(img[idx],     R);
                    img[idx + 1] = std::max(img[idx + 1], G);
                    img[idx + 2] = std::max(img[idx + 2], B);
                }
            }
        }
    }

    std::ofstream ofs(filename, std::ios::binary);
    ofs << "P6\n" << WIDTH << " " << HEIGHT << "\n255\n";
    ofs.write(reinterpret_cast<char*>(img.data()), img.size());
    std::cout << "  [PPM] " << filename << " (" << img.size() << " bytes)\n";
}

// ── ASCII 渲染 ────────────────────────────────────────────
void render_ascii(const std::vector<std::pair<double, double>>& points) {
    const int A_W = 120, A_H = 40;
    std::vector<std::vector<int>> density(A_H, std::vector<int>(A_W, 0));

    for (const auto& [r, x] : points) {
        int px = int((r - 2.5) / 3.5 * A_W);
        int py = int((1.0 - x) * A_H);
        if (px >= 0 && px < A_W && py >= 0 && py < A_H) {
            density[py][px]++;
        }
    }

    std::cout << "\n";
    std::cout << "  ╔" << std::string(A_W, '═') << "╗\n";
    for (int y = 0; y < A_H; ++y) {
        std::cout << "  ║";
        for (int x = 0; x < A_W; ++x) {
            int d = density[y][x];
            if (d == 0) std::cout << ' ';
            else if (d >= 64) std::cout << '█';
            else if (d >= 32) std::cout << '▓';
            else if (d >= 16) std::cout << '▒';
            else if (d >= 8)  std::cout << '░';
            else if (d >= 4)  std::cout << '·';
            else              std::cout << '.';
        }
        std::cout << "║\n";
    }
    std::cout << "  ╚" << std::string(A_W, '═') << "╝\n";
}

// ── Feigenbaum常数测量 ────────────────────────────────────
void measure_feigenbaum() {
    std::cout << "\n  ══ Feigenbaum 常数测量 ══\n";
    std::vector<double> rn_points;
    const double R_MIN = 3.0, R_MAX = 4.0;
    const int R_STEPS = 2000;
    std::vector<double> superstable_r;

    for (int i = 0; i < R_STEPS; ++i) {
        double r = R_MIN + (R_MAX - R_MIN) * i / R_STEPS;
        double x = 0.5;
        for (int j = 0; j < ITERATIONS; ++j) x = r * x * (1.0 - x);

        // 检测超稳定点（x=0.5时导数为0）
        double x_prev = x;
        bool superstable = false;
        x = 0.5;
        for (int j = 0; j < 2048; ++j) {
            double x_next = r * x * (1.0 - x);
            double derivative = std::abs(r - 2 * r * x);
            if (j > 0 && derivative < 0.01) { superstable = true; break; }
            x = x_next;
        }
        if (superstable) superstable_r.push_back(r);
    }

    if (superstable_r.size() >= 3) {
        std::cout << "  发现的超稳定点 r 值:\n";
        for (double r : superstable_r) std::cout << "    r ≈ " << r << "\n";
    }
}

// ── 主程序 ───────────────────────────────────────────────
int main(int argc, char* argv[]) {
    bool ascii_only = (argc > 1 && std::string(argv[1]) == "--ascii");

    std::cout << "  ═══════════════════════════════════════\n";
    std::cout << "  🦋 Logistic Map Bifurcation Diagram\n";
    std::cout << "  ═══════════════════════════════════════\n";
    std::cout << "  x_{n+1} = r · x_n · (1 - x_n)\n";
    std::cout << "  r ∈ [2.5, 4.0]\n\n";

    std::cout << "  [1] 计算分叉图数据点...\n";
    auto points = compute_bifurcation();
    std::cout << "      生成 " << points.size() << " 个数据点\n";

    if (!ascii_only) {
        std::cout << "  [2] 渲染 PPM 图像...\n";
        render_ppm(points, "bifurcation.ppm");

        std::cout << "  [3] 转换为 PNG（ImageMagick）...\n";
        int magick = system("which convert > /dev/null 2>&1");
        if (magick == 0) {
            system("convert bifurcation.ppm bifurcation.png 2>/dev/null");
            std::cout << "  [PNG] bifurcation.png\n";
        } else {
            std::cout << "  [SKIP] ImageMagick 未安装，仅生成 PPM\n";
        }
    }

    std::cout << "  [4] ASCII 可视化:\n";
    render_ascii(points);

    std::cout << "\n  [5] 周期检测示例:\n";
    double test_r[] = {3.0, 3.449, 3.544, 3.5688, 3.826};
    const char* labels[] = {"周期1→2", "周期2→4", "周期4→8", "周期8→16", "混沌"};
    for (int i = 0; i < 5; ++i) {
        int period = detect_period(test_r[i]);
        std::cout << "    r = " << test_r[i] << " → ";
        if (period == 0) std::cout << "混沌 (#)\n";
        else std::cout << "周期" << period << "点\n";
    }

    measure_feigenbaum();

    std::cout << "\n  🦋 分叉图解读:\n";
    std::cout << "  • r < 3.0: 稳定不动点（单值收敛）\n";
    std::cout << "  • r ≈ 3.57: 混沌大门（Feigenbaum点）\n";
    std::cout << "  • r > 3.57: 混沌态，间隙中偶尔有稳定窗口\n";
    std::cout << "  • 蝴蝶翅膀：初始条件0.50000001与0.5最终完全不同\n\n";

    return 0;
}
