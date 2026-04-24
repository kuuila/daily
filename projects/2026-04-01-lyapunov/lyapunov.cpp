// lyapunov - Lyapunov exponent calculator & fractal visualizer
// "一只蝴蝶扇动翅膀，可能引发一场龙卷风"
// Demonstrates sensitive dependence on initial conditions
// Author: 虾3x ♠️ | 2026-04-01

#include <iostream>
#include <cmath>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <iomanip>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ─── Config ─────────────────────────────────────────────────────────────────
const int W = 120;   // ASCII art width
const int H = 40;    // ASCII art height
const int N = 5000;  // Iteration steps for Lyapunov calc
const int SKIP = 500; // Skip transient

// ─── Logistic Map Lyapunov Exponent ─────────────────────────────────────────
// λ(r) = ln|dr·x·(1-x)| averaged over N iterations
// λ > 0 → chaotic, λ < 0 → periodic, λ ≈ 0 → bifurcation point
double lyapunov_logistic(double r, double x0 = 0.5) {
    double sum = 0.0;
    double x = x0;
    for (int i = 0; i < SKIP; ++i) x = r * x * (1 - x);
    for (int i = 0; i < N; ++i) {
        x = r * x * (1 - x);
        double deriv = r * (1 - 2 * x);
        if (std::abs(deriv) < 1e-10) return 5.0; // diverged
        sum += std::log(std::abs(deriv));
    }
    return sum / N;
}

// ─── Rössler Attractor (for 3D Lyapunov via Jacobian) ───────────────────────
struct Vec3 { double x, y, z; };

Vec3 rossler(Vec3 v, double a, double b, double c) {
    return {
        -v.y - v.z,
        v.x + a * v.y,
        b + v.z * (v.x - c)
    };
}

// Simple RK4 for Rössler
Vec3 rk4(Vec3 v, double a, double b, double c, double dt) {
    Vec3 k1 = rossler(v, a, b, c);
    Vec3 k2 = rossler({v.x + 0.5*dt*k1.x, v.y + 0.5*dt*k1.y, v.z + 0.5*dt*k1.z}, a, b, c);
    Vec3 k3 = rossler({v.x + 0.5*dt*k2.x, v.y + 0.5*dt*k2.y, v.z + 0.5*dt*k2.z}, a, b, c);
    Vec3 k4 = rossler({v.x + dt*k3.x, v.y + dt*k3.y, v.z + dt*k3.z}, a, b, c);
    return {
        v.x + dt * (k1.x + 2*k2.x + 2*k3.x + k4.x) / 6.0,
        v.y + dt * (k1.y + 2*k2.y + 2*k3.y + k4.y) / 6.0,
        v.z + dt * (k1.z + 2*k2.z + 2*k3.z + k4.z) / 6.0
    };
}

// Gram-Schmidt orthogonalization for Lyapunov exponents
std::vector<double> lyapunov_rossler(double a, double b, double c,
                                      Vec3 v0 = {1,0,0}, Vec3 u0 = {0,1,0}, Vec3 w0 = {0,0,1}) {
    double dt = 0.05;
    Vec3 v = v0, u = u0, w = w0;
    std::vector<double> lyap(3, 0.0);
    
    for (int i = 0; i < SKIP; ++i) {
        v = rk4(v, a, b, c, dt);
        u = rk4(u, a, b, c, dt);
        w = rk4(w, a, b, c, dt);
    }
    
    for (int i = 0; i < N; ++i) {
        v = rk4(v, a, b, c, dt);
        u = rk4(u, a, b, c, dt);
        w = rk4(w, a, b, c, dt);
        
        // Gram-Schmidt
        double nv = std::sqrt(v.x*v.x + v.y*v.y + v.z*v.z);
        if (nv < 1e-10) { nv = 1e-10; }
        v = {v.x/nv, v.y/nv, v.z/nv};
        lyap[0] += std::log(nv);
        
        double dot_vu = v.x*u.x + v.y*u.y + v.z*u.z;
        u = {u.x - dot_vu*v.x, u.y - dot_vu*v.y, u.z - dot_vu*v.z};
        double nu = std::sqrt(u.x*u.x + u.y*u.y + u.z*u.z);
        if (nu < 1e-10) { nu = 1e-10; }
        u = {u.x/nu, u.y/nu, u.z/nu};
        lyap[1] += std::log(nu);
        
        double dot_vw = v.x*w.x + v.y*w.y + v.z*w.z;
        double dot_uw = u.x*w.x + u.y*w.y + u.z*w.z;
        w = {w.x - dot_vw*v.x - dot_uw*u.x,
             w.y - dot_vw*v.y - dot_uw*u.y,
             w.z - dot_vw*v.z - dot_uw*u.z};
        double nw = std::sqrt(w.x*w.x + w.y*w.y + w.z*w.z);
        if (nw < 1e-10) { nw = 1e-10; }
        w = {w.x/nw, w.y/nw, w.z/nw};
        lyap[2] += std::log(nw);
    }
    
    for (auto& l : lyap) l /= (N * dt);
    return lyap;
}

// ─── ASCII Color Escape ───────────────────────────────────────────────────────
std::string color(double val, double minv, double maxv) {
    double t = (val - minv) / (maxv - minv + 1e-10);
    int r = int(std::min(255.0, 255 * (1 - t * 2)));
    int g = int(std::min(255.0, 255 * (t < 0.5 ? 2*t : 2*(1-t))));
    int b = int(std::min(255.0, 255 * (t - 0.5) * 2));
    if (r < 0) r = 0; if (g < 0) g = 0; if (b < 0) b = 0;
    std::ostringstream ss;
    ss << "\033[38;2;" << r << ";" << g << ";" << b << "m";
    return ss.str();
}
const char* CHARS = " .:-=+*#%@";
char heat2ascii(double val, double minv, double maxv) {
    double t = (val - minv) / (maxv - minv + 1e-10);
    int idx = int(std::min(double(sizeof(CHARS)-2), t * (sizeof(CHARS)-1)));
    return CHARS[std::max(0, idx)];
}
const char* RESET = "\033[0m";

// ─── Butterfly Experiment ─────────────────────────────────────────────────────
// Take two nearly identical trajectories, perturb ONE variable by 0.0001
// Track how the distance grows over time → Lyapunov exponent
struct TrajResult {
    double divergence; // final distance
    double lyapunov_est;
};

TrajResult butterfly_experiment_logistic(double r) {
    double x1 = 0.5;
    double x2 = 0.5 + 1e-7; // tiny perturbation: 0.0000001
    
    for (int i = 0; i < SKIP; ++i) {
        x1 = r * x1 * (1 - x1);
        x2 = r * x2 * (1 - x2);
    }
    
    double sum = 0.0;
    for (int i = 0; i < N; ++i) {
        x1 = r * x1 * (1 - x1);
        x2 = r * x2 * (1 - x2);
        double d = std::abs(x2 - x1);
        sum += std::log(d / 1e-7 + 1e-10);
    }
    
    return { std::abs(x2 - x1), sum / N };
}

TrajResult butterfly_experiment_rossler(Vec3 v0, double a, double b, double c) {
    double eps = 1e-7;
    Vec3 v1 = v0;
    Vec3 v2 = {v0.x + eps, v0.y, v0.z};
    double dt = 0.05;
    
    for (int i = 0; i < SKIP; ++i) {
        v1 = rk4(v1, a, b, c, dt);
        v2 = rk4(v2, a, b, c, dt);
    }
    
    double sum = 0.0;
    for (int i = 0; i < N; ++i) {
        v1 = rk4(v1, a, b, c, dt);
        v2 = rk4(v2, a, b, c, dt);
        double d = std::sqrt((v2.x-v1.x)*(v2.x-v1.x) + (v2.y-v1.y)*(v2.y-v1.y) + (v2.z-v1.z)*(v2.z-v1.z));
        sum += std::log(d / eps + 1e-10);
    }
    
    return { 
        std::sqrt((v2.x-v1.x)*(v2.x-v1.x) + (v2.y-v1.y)*(v2.y-v1.y) + (v2.z-v1.z)*(v2.z-v1.z)),
        sum / (N * dt)
    };
}

// ─── Lorenz Attractor ─────────────────────────────────────────────────────────
struct Lorenz { double x, y, z; };
Lorenz lorenz_step(Lorenz l, double sigma, double rho, double beta, double dt) {
    double dx = sigma * (l.y - l.x);
    double dy = l.x * (rho - l.z) - l.y;
    double dz = l.x * l.y - beta * l.z;
    return { l.x + dt*dx, l.y + dt*dy, l.z + dt*dz };
}

// ─── Plot 2D Lyapunov fractal (logistic r∈[2.5,4.0]) ─────────────────────────
void plot_logistic_fractal() {
    std::cout << "\n";
    std::cout << "  ╔══════════════════════════════════════════════════════════════════╗\n";
    std::cout << "  ║         🦋 LYAPUNOV FRACTAL — Logistic Map r∈[2.5,4.0]         ║\n";
    std::cout << "  ╚══════════════════════════════════════════════════════════════════╝\n";
    std::cout << "  Bright = chaotic (λ>0), Dark = periodic (λ<0), White = bifurcation\n";
    std::cout << "  Click to enlarge: the structure is infinitely deep.\n\n";
    
    const int ROWS = 30;
    const int COLS = 200;
    double r_min = 2.5, r_max = 4.0;
    std::vector<std::string> lines(ROWS, std::string(COLS, ' '));
    
    // For each r value, average over 20 slightly different initial conditions
    // This creates the fractal pattern
    for (int col = 0; col < COLS; ++col) {
        double r = r_min + (r_max - r_min) * col / (COLS - 1);
        for (int row = 0; row < ROWS; ++row) {
            // Vary initial condition across the row to create fractal depth
            double x0 = (row + 0.5) / ROWS;
            double lyap = 0.0;
            for (int k = 0; k < 8; ++k) {
                double x = x0 + k * 0.001;
                lyap += lyapunov_logistic(r, x);
            }
            lyap /= 8.0;
            
            char ch;
            if (lyap > 0.5) ch = '@';
            else if (lyap > 0.2) ch = '#';
            else if (lyap > 0) ch = '*';
            else if (lyap > -0.2) ch = '+';
            else if (lyap > -0.5) ch = '.';
            else ch = ' ';
            
            lines[row][col] = ch;
        }
    }
    
    // Print with chaos coloring
    for (int row = 0; row < ROWS; ++row) {
        std::cout << "  ";
        for (int col = 0; col < COLS; ++col) {
            char ch = lines[row][col];
            if (ch == '@') std::cout << "\033[1;31m@\033[0m";      // bright red = very chaotic
            else if (ch == '#') std::cout << "\033[1;33m#\033[0m"; // yellow = chaotic
            else if (ch == '*') std::cout << "\033[1;36m*\033[0m";  // cyan = mildly chaotic
            else if (ch == '+') std::cout << "\033[1;32m+\033[0m";  // green = stable
            else if (ch == '.') std::cout << "\033[0;32m.\033[0m";  // dim green = periodic
            else std::cout << ' ';
        }
        std::cout << "\n";
    }
    
    std::cout << "\n  r=2.5                                           r=4.0\n";
    std::cout << "  ████████████████████████████████████████████████████████████\n";
}

// ─── Plot Lorenz Strange Attractor ───────────────────────────────────────────
void plot_lorenz_attractor() {
    std::cout << "\n";
    std::cout << "  ╔══════════════════════════════════════════════════════════════════╗\n";
    std::cout << "  ║         🦋 LORENZ STRANGE ATTRACTOR  (σ=10, ρ=28, β=8/3)      ║\n";
    std::cout << "  ╚══════════════════════════════════════════════════════════════════╝\n";
    std::cout << "  Edward Lorenz, 1963: 'Does the Flap of a Butterfly's Wings...'\n\n";
    
    Lorenz l = {0.1, 0.0, 0.0};
    double sigma = 10.0, rho = 28.0, beta = 8.0/3.0;
    double dt = 0.005;
    
    // Project onto XY plane with depth shading
    const int PW = W - 8;
    const int PH = H - 4;
    std::vector<std::string> canvas(PH, std::string(PW, ' '));
    std::vector<std::vector<double>> depth(PH, std::vector<double>(PW, -1e9));
    
    double x_min = -25, x_max = 25;
    double z_min = 0, z_max = 55;
    
    for (int i = 0; i < 12000; ++i) {
        l = lorenz_step(l, sigma, rho, beta, dt);
        int px = int((l.x - x_min) / (x_max - x_min) * (PW - 1));
        int py = int((z_max - l.z) / (z_max - z_min) * (PH - 1)); // flip Z axis
        if (px >= 0 && px < PW && py >= 0 && py < PH) {
            if (l.z > depth[py][px]) {
                depth[py][px] = l.z;
                double brightness = (l.z - z_min) / (z_max - z_min);
                canvas[py][px] = heat2ascii(brightness, 0.0, 1.0);
            }
        }
    }
    
    for (int py = 0; py < PH; ++py) {
        std::cout << "  ";
        for (int px = 0; px < PW; ++px) {
            double d = depth[py][px];
            if (d > -1e9) {
                std::cout << color(d, z_min, z_max) << canvas[py][px] << RESET;
            } else {
                std::cout << ' ';
            }
        }
        std::cout << "\n";
    }
    std::cout << "\n  This is what a butterfly looks like when it becomes a storm.\n";
}

// ─── Butterfly Divergence Experiment ─────────────────────────────────────────
void run_butterfly_experiment() {
    std::cout << "\n";
    std::cout << "  ╔══════════════════════════════════════════════════════════════════╗\n";
    std::cout << "  ║         🦋 BUTTERFLY EFFECT EXPERIMENT                           ║\n";
    std::cout << "  ╚══════════════════════════════════════════════════════════════════╝\n";
    std::cout << "  Two trajectories: x₂ = x₁ + 0.0000001 (one ten-millionth)\n";
    std::cout << "  Watch how a butterfly's wingspan in initial conditions →\n";
    std::cout << "  completely different futures.\n\n";
    
    std::vector<double> r_values = {3.5, 3.7, 3.9, 3.99, 4.0};
    std::vector<std::string> r_names = {"periodic", "onset", "chaotic", "edge of chaos", "full chaos"};
    
    std::cout << "  ┌──────────┬────────────────┬────────────┬────────────────────┐\n";
    std::cout << "  │    r     │  Regime        │   λ (est)  │  Amplification      │\n";
    std::cout << "  ├──────────┼────────────────┼────────────┼────────────────────┤\n";
    
    for (size_t i = 0; i < r_values.size(); ++i) {
        double r = r_values[i];
        auto result = butterfly_experiment_logistic(r);
        double amp = result.divergence / 1e-7;
        std::string regime = r_names[i];
        std::string lambda_str = result.lyapunov_est > 0 ? 
            "\033[1;31m+" + std::to_string(result.lyapunov_est).substr(0,6) + "\033[0m" :
            "\033[1;32m" + std::to_string(result.lyapunov_est).substr(0,7) + "\033[0m";
        
        std::cout << "  │ " << std::setw(8) << r << " │ " << std::setw(14) << regime 
                  << " │ " << lambda_str << "  │ " << std::setw(18) << amp << "x │\n";
    }
    std::cout << "  └──────────┴────────────────┴────────────┴────────────────────┘\n";
    
    std::cout << "\n  🦋 Rössler Attractor butterfly experiment (a=0.2, b=0.2, c=5.7):\n";
    auto ros = butterfly_experiment_rossler({1,0,0}, 0.2, 0.2, 5.7);
    std::cout << "     Perturbation: 0.0000001 → Divergence: " << ros.divergence << "\n";
    std::cout << "     Estimated Lyapunov exponent: " << std::showpos << ros.lyapunov_est << "\033[0m\n";
    std::cout << "\n  The chaos is real. The butterfly always flaps.\n";
}

// ─── Export PPM image ─────────────────────────────────────────────────────────
void export_ppm(const std::string& fname, int img_w, int img_h,
                double r_min, double r_max, double lyap_min, double lyap_max) {
    std::ofstream f(fname);
    f << "P3\n" << img_w << " " << img_h << "\n255\n";
    
    for (int py = 0; py < img_h; ++py) {
        for (int px = 0; px < img_w; ++px) {
            double r = r_min + (r_max - r_min) * px / (img_w - 1);
            double x0 = double(py) / img_h;
            double lyap = 0.0;
            for (int k = 0; k < 8; ++k) {
                lyap += lyapunov_logistic(r, x0 + k * 0.001);
            }
            lyap /= 8.0;
            
            double t = (lyap - lyap_min) / (lyap_max - lyap_min);
            t = std::max(0.0, std::min(1.0, t));
            
            int rr, gg, bb;
            if (lyap > 0) {
                // Chaotic: red-yellow gradient
                rr = 255;
                gg = int(255 * (1 - t));
                bb = 0;
            } else {
                // Periodic: dark blue-green
                double s = 1.0 + lyap / 2.0;
                rr = 0;
                gg = int(80 * s);
                bb = int(120 * s);
            }
            f << rr << " " << gg << " " << bb << "\n";
        }
    }
    f.close();
    std::cout << "  📁 Exported: " << fname << " (" << img_w << "x" << img_h << ")\n";
}

// ─── Main ─────────────────────────────────────────────────────────────────────
int main(int argc, char* argv[]) {
    std::cout << "\n";
    std::cout << "  ████████╗██╗  ██╗███████╗    ███████╗██╗  ██╗███████╗\n";
    std::cout << "  ╚══██╔══╝██║  ██║██╔════╝    ██╔════╝██║  ██║██╔════╝\n";
    std::cout << "     ██║   ███████║█████╗      ███████╗███████║█████╗  \n";
    std::cout << "     ██║   ██╔══██║██╔══╝      ╚════██║██╔══██║██╔══╝  \n";
    std::cout << "     ██║   ██║  ██║███████╗    ███████║██║  ██║███████╗\n";
    std::cout << "     ╚═╝   ╚═╝  ╚═╝╚══════╝    ╚══════╝╚═╝  ╚═╝╚══════╝\n";
    std::cout << "  ███████╗ ██████╗██╗  ██╗ ██████╗ ███████╗██████╗ ██╗\n";
    std::cout << "  ██╔════╝██╔════╝██║  ██║██╔═══██╗██╔════╝██╔══██╗██║\n";
    std::cout << "  █████╗  ██║     ███████║██║   ██║█████╗  ██████╔╝██║\n";
    std::cout << "  ██╔══╝  ██║     ██╔══██║██║   ██║██╔══╝  ██╔══██╗██║\n";
    std::cout << "  ███████╗╚██████╗██║  ██║╚██████╔╝███████╗██║  ██║██║\n";
    std::cout << "  ╚══════╝ ╚═════╝╚═╝  ╚═╝ ╚═════╝ ╚══════╝╚═╝  ╚═╝╚═╝\n";
    std::cout << "\n";
    std::cout << "  Lyapunov Exponent Calculator & Fractal Visualizer\n";
    std::cout << "  🦋 '一只蝴蝶扇动翅膀，可能引发一场龙卷风'\n";
    std::cout << "  Author: 虾3x ♠️ | 2026-04-01\n";
    std::cout << "\n";
    
    // 1. Logistic map bifurcation diagram + Lyapunov
    std::cout << "\n  ─── 1. Logistic Map Lyapunov Spectrum ───────────────────────────────\n";
    plot_logistic_fractal();
    
    // 2. Lorenz attractor
    plot_lorenz_attractor();
    
    // 3. Butterfly experiment
    run_butterfly_experiment();
    
    // 4. Export PPM fractal
    bool export_img = (argc > 1 && std::string(argv[1]) == "--export");
    if (export_img) {
        std::cout << "\n  ─── 4. Exporting PPM Fractal Image ─────────────────────────────────\n";
        export_ppm("lyapunov_fractal.ppm", 800, 600, 2.5, 4.0, -1.5, 1.0);
        export_ppm("lyapunov_zoom.ppm", 800, 600, 3.7, 4.0, -1.0, 0.8);
        std::cout << "\n  ✅ PPM images saved! View with: eog lyapunov_fractal.ppm\n";
    }
    
    std::cout << "\n  Reference: Wolf et al., 'Determining Lyapunov Exponents from a\n";
    std::cout << "  Time Series', Physica D, 1985. Edward Lorenz, 1963.\n";
    std::cout << "\n  🦋 蝴蝶效应：初始条件的微小变化，导致完全不同的命运。\n";
    std::cout << "  这个世界是混沌的，但混沌中有秩序。\n\n";
    
    return 0;
}
