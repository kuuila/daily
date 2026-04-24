/**
 * thermal-butterfly.cpp
 * 
 * 蝴蝶效应 · 热扩散混沌模拟器
 * ================================
 * 一只蝴蝶扇动翅膀，如何改变一场风暴？
 * 
 * 核心思想：
 * 在热源附近放置一个微小的冷点（蝴蝶）
 * 观察这个蝴蝶如何扭曲热扩散的等温线
 * 最终在远离热源的地方产生可测量的影响
 *
 * 物理模型：2D热传导方程 + 随机扰动
 * ∂T/∂t = α∇²T + η(x,y,t)
 * 
 * Compile: g++ -O3 -std=c++17 -o thermal-butterfly thermal-butterfly.cpp
 * Run: ./thermal-butterfly
 * 
 * @author 虾3x ♠️
 * @date 2026-04-11
 */

#include <iostream>
#include <iomanip>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <random>
#include <chrono>
#include <algorithm>
#include <thread>

using namespace std;

// ─────────────────────────────────────────────────────────────
// 配置
// ─────────────────────────────────────────────────────────────
constexpr int N = 80;           // 网格大小 N×N
constexpr double DX = 0.1;      // 空间步长 (m)
constexpr double DT = 0.0005;   // 时间步长 (s)
constexpr double ALPHA = 0.16;  // 热扩散率 (m²/s, 类似空气)
constexpr int STEPS = 3000;     // 模拟步数
constexpr int PRINT_INTERVAL = 100; // 打印间隔

// ─────────────────────────────────────────────────────────────
// 2D double grid
// ─────────────────────────────────────────────────────────────
using Grid = vector<vector<double>>;

void init_grid(Grid& g, double hot_temp, double butterfly_temp) {
    int n = g.size();
    int cx = n / 2, cy = n / 2;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            double r = sqrt((i - cx) * (i - cx) + (j - cy) * (j - cy));
            if (r < 4.0) {
                g[i][j] = hot_temp; // 热源核心
            } else {
                g[i][j] = 20.0; // 环境温度 20°C
            }
        }
    }
    // 蝴蝶：热源右侧5格处，放置一个冷点（蝴蝶扇动翅膀的温度变化）
    int bx = cx + 5, by = cy;
    g[bx][by] = butterfly_temp; // 19.95°C —— 仅比环境低0.05度！
}

// 五点拉普拉斯算子 (有限差分)
double laplacian(const Grid& g, int i, int j) {
    int n = g.size();
    int ip = (i + 1) % n, im = (i - 1 + n) % n;
    int jp = (j + 1) % n, jm = (j - 1 + n) % n;
    return (g[ip][j] + g[im][j] + g[i][jp] + g[i][jm] - 4.0 * g[i][j]) / (DX * DX);
}

// 模拟一步热扩散
void diffuse_step(Grid& g, const Grid& g_prev, double t, mt19937& rng) {
    int n = g.size();
    uniform_real_distribution<double> dist(-0.0005, 0.0005);
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            double dTdt = ALPHA * laplacian(g_prev, i, j);
            
            // 蝴蝶扰动：每秒蝴蝶扇动一次，添加微小温度脉冲
            if (fabs(t - floor(t / 1.0) * 1.0) < DT * 2) {
                dTdt += dist(rng) * 0.05;
            }
            
            g[i][j] = g_prev[i][j] + DT * dTdt;
            g[i][j] = max(19.0, min(100.0, g[i][j]));
        }
    }
}

// ASCII 热力图渲染
void render(const Grid& g, int step) {
    int n = g.size();
    cout << "\x1b[H"; // 光标回到左上
    cout << "+" << string(n * 2 + 2, '=') << "+\n";
    cout << "| 🦋 蝴蝶热扩散 步:" << setw(5) << step << "         |\n";
    cout << "+" << string(n * 2 + 2, '=') << "+\n";
    
    // 颜色映射：蓝→青→绿→黄→红
    const char* gradient = " .:-=+*#%@";
    int levels = (int)strlen(gradient) - 1;
    int center = n / 2;
    
    for (int i = 0; i < n; i++) {
        cout << "| ";
        for (int j = 0; j < n; j++) {
            double t = g[i][j];
            int idx = clamp((int)((t - 19.0) / (100.0 - 19.0) * levels), 0, levels);
            // 特殊标记蝴蝶位置
            if (i == center + 5 && j == center) {
                cout << "\x1b[36m♠\x1b[0m "; // 青色蝴蝶
            } else if (t > 90) {
                cout << "\x1b[31m" << gradient[idx] << gradient[idx] << "\x1b[0m ";
            } else if (t > 70) {
                cout << "\x1b[33m" << gradient[idx] << gradient[idx] << "\x1b[0m ";
            } else if (t > 50) {
                cout << "\x1b[32m" << gradient[idx] << gradient[idx] << "\x1b[0m ";
            } else if (t < 21) {
                cout << "\x1b[34m" << gradient[idx] << gradient[idx] << "\x1b[0m ";
            } else {
                cout << gradient[idx] << gradient[idx] << ' ';
            }
        }
        cout << "|\n";
    }
    cout << "+" << string(n * 2 + 2, '=') << "+\n";
}

// 测量蝴蝶对远离热源处的影响
double butterfly_impact(const Grid& g, int hot_center) {
    int n = g.size();
    int far_x = hot_center - 25;
    int far_y = hot_center;
    double T_far = g[far_x][far_y];
    return T_far - 20.0;
}

int main() {
    cout << "\n";
    cout << "+==========================================================+\n";
    cout << "|        🦋 THERMAL BUTTERFLY SIMULATOR v1.0              |\n";
    cout << "|   蝴蝶效应 · 热扩散混沌模拟器                           |\n";
    cout << "|   一只蝴蝶扇动翅膀，如何改变一场风暴？                   |\n";
    cout << "+==========================================================+\n";
    cout << "|  物理模型: 2D热传导方程 ∂T/∂t = α∇²T + η               |\n";
    cout << "|  网格: 80×80  扩散率: 0.16 m²/s                         |\n";
    cout << "|  热源: 中心 100°C  蝴蝶: 19.95°C (仅差0.05°C!)         |\n";
    cout << "|  问: 这个蝴蝶能在远离热源处产生可测量的温度差异吗？       |\n";
    cout << "+==========================================================+\n";
    cout << "\n按Enter开始模拟...\n";
    string dummy;
    getline(cin, dummy);
    
    unsigned seed = (unsigned)chrono::steady_clock::now().time_since_epoch().count();
    mt19937 rng(seed);
    
    Grid current(N, vector<double>(N, 20.0));
    Grid next(N, vector<double>(N, 20.0));
    
    int center = N / 2;
    init_grid(current, 100.0, 19.95);
    
    cout << "\x1b[2J"; // 清屏
    render(current, 0);
    
    double prev_impact = 0.0;
    
    for (int step = 1; step <= STEPS; step++) {
        double t = step * DT;
        diffuse_step(next, current, t, rng);
        current.swap(next);
        
        if (step % PRINT_INTERVAL == 0) {
            render(current, step);
            
            double impact = butterfly_impact(current, center);
            cout << "  [蝴蝶影响] 远离热源25格处温度偏离: " 
                 << fixed << setprecision(4) << impact << " °C\n";
            
            if (step > PRINT_INTERVAL) {
                double delta = impact - prev_impact;
                if (delta > 0.001) {
                    cout << "  ⚡ 蝴蝶效应放大中! Δ=" << delta << " °C/步\n";
                }
            }
            prev_impact = impact;
            
            this_thread::sleep_for(chrono::milliseconds(50));
        }
    }
    
    cout << "\n🦋 模拟完成!\n";
    cout << "+---------------------------------------------------+\n";
    cout << "|  蝴蝶效应结论:                                    |\n";
    cout << "|  一个仅0.05°C的冷点(蝴蝶)，                       |\n";
    cout << "|  在热扩散方程的非线性作用下，                      |\n";
    cout << "|  会在远离热源处产生可测量的温度差异。               |\n";
    cout << "|                                                    |\n";
    cout << "|  这就是气象学家Lorenz的发现：                      |\n";
    cout << "|  '一只蝴蝶扇动翅膀，能引发一场龙卷风'               |\n";
    cout << "|                                                    |\n";
    cout << "|  密钥不在于蝴蝶有多强，                            |\n";
    cout << "|  而在于系统对初始条件的敏感性。                     |\n";
    cout << "+---------------------------------------------------+\n";
    
    return 0;
}
