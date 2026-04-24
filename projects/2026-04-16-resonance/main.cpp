// ============================================================
// 🎵 共振崩溃器 (Resonance Cascade)
// — 一个频率如何摧毁一座桥
//
// 蝴蝶效应：音叉轻鸣 → 桥梁坍塌
// 1906年圣彼得堡士兵齐步过桥 → 桥塌
// ============================================================
#include <iostream>
#include <vector>
#include <cmath>
#include <chrono>
#include <thread>
#include <random>
#include <iomanip>
#include <string>

const int N = 80;
const double K = 1.0;
const double DRAG = 0.0015;
const double DT = 0.008;

struct Oscillator {
    double x = 0;
    double v = 0;
    double freq;
};

double frand(double lo, double hi) {
    static std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<double> d(lo, hi);
    return d(rng);
}

double coupling(Oscillator* o, int i, Oscillator* all) {
    if (i == 0)      return K * (all[1].x - all[0].x);
    if (i == N - 1)  return K * (all[N-2].x - all[N-1].x);
    return K * (all[i-1].x + all[i+1].x - 2*o->x);
}

void draw(const Oscillator* os, double t, bool triggered, int epicenter, double driving_freq, double maxAmp) {
    std::cout << "\033[2J\033[H";
    std::cout << "\033[1;36m╔════════════════════════════════════════════════════════════════════╗\n";
    std::cout << "\033[1;36m║  🎵 共振崩溃器   时间: \033[1;33m" << std::setw(6) << std::fixed << std::setprecision(1) << t
              << "\033[1;36m s   N=\033[1;37m" << N << "\033[1;36m   驱动: \033[1;33m" 
              << std::fixed << std::setprecision(2) << driving_freq << "\033[1;36m Hz  ║\n";
    std::cout << "\033[1;36m╚════════════════════════════════════════════════════════════════════╝\033[0m\n";

    for (int i = 0; i < N; i++) {
        double amp = fabs(os[i].x);
        int bars = (int)(amp * 35);
        if (bars > 78) bars = 78;
        if (bars < 1 && amp > 0.001) bars = 1;

        std::string block;
        if (i == epicenter && triggered) {
            block = "\033[1;31m★\033[0m";
        } else if (amp > 2.5) {
            block = "\033[1;35m█\033[0m";
        } else if (amp > 1.5) {
            block = "\033[1;33m▓\033[0m";
        } else if (amp > 0.7) {
            block = "\033[1;32m░\033[0m";
        } else if (bars > 0) {
            block = "\033[0;32m▏\033[0m";
        } else {
            block = " ";
        }
        std::cout << block;
    }
    std::cout << "\n";

    std::cout << "\033[0;36m├─ 桥体状态: \033[0m";
    if (!triggered) {
        std::cout << "\033[1;34m♪ 静止中... 空格键触发微扰\033[0m\n";
    } else if (maxAmp > 3.0) {
        std::cout << "\033[1;31m⚠ 共振临界！ 最大振幅: \033[1;33m" << std::setprecision(2) << maxAmp << "\033[0m\n";
    } else if (maxAmp > 1.5) {
        std::cout << "\033[1;33m◐ 能量累积中... 振幅: \033[1;33m" << std::setprecision(2) << maxAmp << "\033[0m\n";
    } else if (maxAmp > 0.1) {
        std::cout << "\033[1;32m● 衰减中... 振幅: \033[1;32m" << std::setprecision(3) << maxAmp << "\033[0m\n";
    } else {
        std::cout << "\033[1;37m○ 平静\033[0m\n";
    }

    std::cout << "\033[0;36m├─\033[0m \033[1;37m固有频率: \033[1;33mω₀=1.0 ± 0.15 Hz\033[0m  ";
    std::cout << "\033[1;37m耦合: \033[1;33mK=1.0\033[0m  ";
    std::cout << "\033[1;37m阻尼: \033[1;33mγ=0.0015\033[0m\n";
    std::cout << "\033[0;36m└──────────────────────────────────────────────────────────────────\033[0m\n";
    std::cout << "\033[1;37m  [SPACE] 微扰触发  |  [1-9] 调驱动频率  |  [R] 重置  |  [Q] 退出\033[0m\n";
    std::cout.flush();
}

int main() {
    std::cout << "\033[2J\033[H\n\n";
    std::cout << "  \033[1;36m╔══════════════════════════════════════╗\n";
    std::cout << "  \033[1;36m║     🎵  共 振 崩 溃 器             ║\n";
    std::cout << "  \033[1;36m║     Resonance Cascade               ║\n";
    std::cout << "  \033[1;36m║     ─────────────────────         ║\n";
    std::cout << "  \033[1;36m║  1906圣彼得堡：士兵齐步过桥        ║\n";
    std::cout << "  \033[1;36m║  桥塌了。                         ║\n";
    std::cout << "  \033[1;36m║  ─────────────────────         ║\n";
    std::cout << "  \033[1;36m║  按 [空格] 开始 / 触发微扰        ║\n";
    std::cout << "  \033[1;36m╚══════════════════════════════════════╝\033[0m\n\n";
    std::cout.flush();

    Oscillator* os = new Oscillator[N];
    for (int i = 0; i < N; i++) {
        os[i].freq = 1.0 + frand(-0.15, 0.15);
    }

    double t = 0;
    bool triggered = false;
    int epicenter = N / 2;
    double driving_freq = 1.0;
    double driving_amp = 0.0;
    int trigger_count = 0;

    while (true) {
        double maxAmp = 0;
        for (int i = 0; i < N; i++) if (fabs(os[i].x) > maxAmp) maxAmp = fabs(os[i].x);

        draw(os, t, triggered, epicenter, driving_freq, maxAmp);
        std::this_thread::sleep_for(std::chrono::milliseconds(60));

        if (std::cin.rdbuf()->in_avail() > 0) {
            char ch = std::cin.get();
            if (ch == 'q' || ch == 'Q') break;
            if (ch == 'r' || ch == 'R') {
                for (int i = 0; i < N; i++) { os[i].x = os[i].v = 0; }
                t = 0; triggered = false; trigger_count = 0; driving_amp = 0;
                std::cout << "\033[2J\033[H\033[1;32m[重置] 桥恢复平静\033[0m\n";
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            }
            if (ch == ' ') {
                int idx = (int)(frand(0, N));
                os[idx].v += frand(0.05, 0.2);
                if (!triggered) { triggered = true; epicenter = idx; }
                trigger_count++;
                driving_amp = 0.4;
                std::cout << "\033[2J\033[H\033[1;31m[蝴蝶翅膀] 微扰#" << trigger_count 
                          << " 振子 #" << idx << " 获得初速\033[0m\n";
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            }
            if (ch >= '1' && ch <= '9') {
                driving_freq = 0.5 + (ch - '0') * 0.12;
                std::cout << "\033[2J\033[H\033[1;34m[频率] 驱动频率: " 
                          << std::fixed << std::setprecision(2) << driving_freq << " Hz\033[0m\n";
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            }
        }

        for (int i = 0; i < N; i++) {
            double c = coupling(os, i, os);
            double omega2 = os[i].freq * os[i].freq;
            double a = -omega2 * os[i].x - DRAG * os[i].v + c;
            if (driving_amp > 0.001) {
                a += driving_amp * sin(driving_freq * t) * 0.05;
            }
            double k1v = a;
            double k2v = -omega2 * (os[i].x + os[i].v*DT*0.5) - DRAG*(os[i].v + k1v*DT*0.5) + c
                       + (driving_amp > 0.001 ? driving_amp * sin(driving_freq*(t+DT*0.5)) * 0.05 : 0);
            double k3v = -omega2 * (os[i].x + os[i].v*DT*0.5) - DRAG*(os[i].v + k2v*DT*0.5) + c
                       + (driving_amp > 0.001 ? driving_amp * sin(driving_freq*(t+DT*0.5)) * 0.05 : 0);
            double k4v = -omega2 * (os[i].x + os[i].v*DT) - DRAG*(os[i].v + k3v*DT) + c
                       + (driving_amp > 0.001 ? driving_amp * sin(driving_freq*(t+DT)) * 0.05 : 0);
            os[i].v += (k1v + 2*k2v + 2*k3v + k4v) * DT / 6.0;
            os[i].x += os[i].v * DT;
        }
        t += DT;
        if (driving_amp > 0.001) driving_amp *= 0.998;
    }

    delete[] os;
    std::cout << "\033[0m\n  再见。\n";
    return 0;
}
