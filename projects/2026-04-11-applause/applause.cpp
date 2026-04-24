/**
 *  🦋 APPLAUSE SYNCHRONIZER — 掌声同步器
 *  Kuramoto振子网络: 单人行为变化如何引发全场相变
 *  
 *  蝴蝶效应: 一个观众开始整齐地鼓掌 → 整个剧场突然同步
 *  C++17 + ANSI Terminal | 编译: g++ -O3 -std=c++17 applause.cpp -o applause
 */

#include <bits/stdc++.h>
#include <cmath>
#include <random>
#include <chrono>
#include <unistd.h>
using namespace std;

struct Oscillator {
    double phase;      // 相位 [0, 2π]
    double freq;       // 固有频率 (个人节奏感)
    bool clapping = false;
};

int main() {
    const int N = 60;              // 60个观众
    const double K = 2.5;          // 耦合强度
    const double DT = 0.05;         // 时间步长
    const int STEPS = 600;          // 模拟步数
    const double OMEGA_SPREAD = 0.8; // 频率分散度
    
    // 初始化振子
    random_device rd;
    mt19937 gen(rd());
    uniform_real_distribution<> freq_dist(0.8, 1.2);
    uniform_real_distribution<> phase_dist(0.0, 2 * M_PI);
    
    vector<Oscillator> osc(N);
    for (int i = 0; i < N; i++) {
        osc[i].phase = phase_dist(gen);
        osc[i].freq = freq_dist(gen);
    }
    
    // 注入蝴蝶: 第10个观众开始整齐地鼓掌
    osc[9].clapping = true;
    osc[9].phase = 0.0;
    osc[9].freq = 1.0;
    
    cout << "\033[2J\033[H";
    cout << "🌀 APPLAUSE SYNCHRONIZER — 掌声同步器\n";
    cout << "═══════════════════════════════════════════\n";
    cout << "60个观众 · K=" << K << " · 注入蝴蝶: osc[9]\n";
    cout << "═══════════════════════════════════════════\n\n";
    
    auto order_param = [&](const vector<Oscillator>& o) {
        double sx = 0, sy = 0;
        for (auto& osc : o) sx += cos(osc.phase), sy += sin(osc.phase);
        return sqrt(sx*sx + sy*sy) / N;  // r ∈ [0,1], 1=完全同步
    };
    
    auto draw = [&](const vector<Oscillator>& o, double r, int t) {
        cout << "\033[H";
        cout << "🌀 APPLAUSE SYNCHRONIZER\n";
        cout << "═══════════════════════════════════════════\n";
        cout << "t=" << t << " | r=" << fixed << setprecision(3) << r << " ";
        if (r < 0.3) cout << "🔇 沉默";
        else if (r < 0.6) cout << "🔉 零散";
        else if (r < 0.85) cout << "🔊 渐强";
        else cout << "👏 同步!";
        cout << "\n───────────────────────────────────────────\n";
        
        // 环形相位图: 每个观众一个点
        cout << "相位环 [0=右, π=左]:\n ";
        for (int i = 0; i < N; i++) {
            int pos = int((o[i].phase / (2*M_PI)) * 59);
            if (i == 9) { cout << "\033[33m@\033[0m"; continue; } // 蝴蝶标黄
            if (o[i].clapping && r > 0.5) { cout << "\033[32m●\033[0m"; continue; } // 同步后绿色
            if (o[i].clapping) { cout << "\033[31m●\033[0m"; continue; } // 鼓掌中红色
            cout << "·";
        }
        cout << "\n ";
        for (int i = 0; i < 59; i++) cout << "─";
        cout << "\n  0                               2π\n";
        
        // 同步度条形图
        cout << "同步度: [";
        int bar = int(r * 40);
        for (int i = 0; i < 40; i++) {
            if (i < bar) cout << (i < 20 ? "█" : "▓");
            else cout << "░";
        }
        cout << "] " << fixed << setprecision(1) << (r*100) << "%\n";
        
        // 底部时间线
        cout << "───────────────────────────────────────────\n";
        cout << "🦋 蝴蝶效应: 1个观众(位置9)改变行为 → ?\n";
        usleep(50000);
    };
    
    // 模拟Kuramoto方程: dθ/dt = ω + (K/N) * Σsin(θⱼ-θᵢ)
    for (int step = 0; step < STEPS; step++) {
        double r = order_param(osc);
        draw(osc, r, step);
        
        vector<double> dphase(N, 0.0);
        for (int i = 0; i < N; i++) {
            double coupling = 0.0;
            for (int j = 0; j < N; j++) {
                if (i == j) continue;
                coupling += sin(osc[j].phase - osc[i].phase);
            }
            dphase[i] = osc[i].freq + (K / N) * coupling;
            
            // 蝴蝶翅膀: 第9个振子持续受到微调
            if (i == 9) dphase[i] += 0.3 * sin(-osc[i].phase);
        }
        
        for (int i = 0; i < N; i++) osc[i].phase += dphase[i] * DT;
        
        // 检测相变临界点
        if (step > 50 && r > 0.8) {
            cout << "\n✨ 【相变临界】t=" << step << " — 蝴蝶效应触发！\n";
            cout << "   一人整齐地鼓掌 → 全体突然同步！\n";
            break;
        }
    }
    
    cout << "\n═══════════════════════════════════════════\n";
    cout << "🦋 蝴蝶效应演示完成\n";
    cout << "   一个人的行为改变，通过耦合网络传播，\n";
    cout << "   最终引发全场相变——从混沌到秩序。\n";
    cout << "═══════════════════════════════════════════\n";
    return 0;
}
