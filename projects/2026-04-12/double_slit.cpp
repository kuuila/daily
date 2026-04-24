#include <iostream>
#include <vector>
#include <cmath>
#include <random>
#include <iomanip>
#include <chrono>
#include <complex>
#include <omp.h>

// 量子双缝实验模拟器 - 蝴蝶效应物理版
// 核心：测量行为本身改变系统状态（波函数坍缩）

const double PI = 3.14159265358979323846;

// 相位计算（复振幅叠加）
std::complex<double> phase(double x) {
    return std::complex<double>(std::cos(x), std::sin(x));
}

// 双缝参数
const double SLIT_SEPARATION = 0.1;   // 两缝间距
const double SCREEN_DIST = 1.0;       // 屏幕距离
const double WAVELENGTH = 0.01;       // 波长

// 干涉场强计算（复振幅法）
double intensity(double y, bool observe, std::mt19937& rng) {
    double y1 = SLIT_SEPARATION / 2.0;
    double y2 = -SLIT_SEPARATION / 2.0;
    
    // 路径长度差（决定相位差）
    double r1 = std::sqrt(SCREEN_DIST*SCREEN_DIST + (y - y1)*(y - y1));
    double r2 = std::sqrt(SCREEN_DIST*SCREEN_DIST + (y - y2)*(y - y2));
    double delta = (r1 - r2) * 2 * PI / WAVELENGTH;
    
    if (!observe) {
        // 【无观测】双缝干涉
        std::complex<double> psi1 = phase(0) / r1;
        std::complex<double> psi2 = phase(delta) / r2;
        std::complex<double> psi = psi1 + psi2;
        return std::norm(psi);
    } else {
        // 【有观测】波函数坍缩
        if (rng() % 2 == 0) {
            return 1.0 / (r1 * r1);
        } else {
            return 1.0 / (r2 * r2);
        }
    }
}

int main(int argc, char* argv[]) {
    int particles = 10000;
    bool observe = false;
    
    if (argc > 1) particles = std::atoi(argv[1]);
    if (argc > 2) observe = std::atoi(argv[2]);
    
    std::cout << "═══════════════════════════════════════════════════\n";
    std::cout << "   量子双缝实验模拟器 — 观测者效应演示\n";
    std::cout << "═══════════════════════════════════════════════════\n";
    std::cout << "   粒子数: " << particles << "\n";
    std::cout << "   观测状态: " << (observe ? "【有观测】波函数坍缩" : "【无观测】波函数完整") << "\n";
    std::cout << "═══════════════════════════════════════════════════\n\n";
    
    auto start = std::chrono::high_resolution_clock::now();
    
    const int WIDTH = 80;
    const int HEIGHT = 25;
    std::vector<int> screen(WIDTH, 0);
    double y_max = 0.3;
    
    std::mt19937 rng(42);
    
    #pragma omp parallel
    {
        std::mt19937 rng_local(omp_get_thread_num() * 12345);
        
        #pragma omp for
        for (int i = 0; i < particles; i++) {
            std::uniform_real_distribution<double> dist(-0.3, 0.3);
            double y = dist(rng_local);
            
            int x = int((y + y_max) / (2 * y_max) * (WIDTH - 1));
            x = std::max(0, std::min(WIDTH - 1, x));
            
            double prob = intensity(y, observe, rng_local);
            std::exponential_distribution<double> exp_dist(prob);
            double hit = exp_dist(rng_local);
            
            if (hit < 1.0) {
                #pragma omp atomic
                screen[x]++;
            }
        }
    }
    
    int max_val = 0;
    for (int i = 0; i < WIDTH; i++)
        if (screen[i] > max_val) max_val = screen[i];
    if (max_val == 0) max_val = 1;
    
    int slit1_x = int((SLIT_SEPARATION/2.0 + y_max) / (2*y_max) * (WIDTH-1));
    int slit2_x = int((-SLIT_SEPARATION/2.0 + y_max) / (2*y_max) * (WIDTH-1));
    
    std::cout << "屏幕干涉图样：\n\n";
    
    for (int row = HEIGHT - 1; row >= 0; row--) {
        std::cout << "   ";
        for (int col = 0; col < WIDTH; col++) {
            double normalized = double(screen[col]) / max_val * HEIGHT;
            if (row < normalized) {
                if (col == slit1_x || col == slit2_x) {
                    std::cout << "\033[36m|\033[0m";
                } else {
                    std::cout << "\033[33m#\033[0m";
                }
            } else {
                std::cout << " ";
            }
        }
        std::cout << "\n";
    }
    
    std::cout << "   ";
    for (int col = 0; col < WIDTH; col++) {
        if (col == slit1_x || col == slit2_x) {
            std::cout << "\033[36m#\033[0m";
        } else {
            std::cout << "-";
        }
    }
    std::cout << " <- slits\n";
    
    auto end = std::chrono::high_resolution_clock::now();
    double elapsed = std::chrono::duration<double>(end - start).count();
    
    std::cout << "\n═══════════════════════════════════════════════════\n";
    std::cout << "统计: 粒子=" << particles << " 时间=" << elapsed << "s\n";
    std::cout << "═══════════════════════════════════════════════════\n";
    
    if (!observe) {
        std::cout << "\n无观测=波函数叠加=干涉条纹\n";
        std::cout << "观测=波函数坍缩=无干涉\n";
        std::cout << "对比: ./double_slit 20000 1\n";
    } else {
        std::cout << "\n观测导致叠加态破坏！\n";
        std::cout << "一行代码（测量）改变整个系统命运。\n";
    }
    
    return 0;
}
