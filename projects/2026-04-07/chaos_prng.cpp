/**
 * 🦋 Chaos PRNG - 基于混沌映射的伪随机数生成器
 * Logistic Map + Lyapunov Exponent
 * 一粒沙的蝴蝶效应 → 不可预测的随机种子
 */
#include <iostream>
#include <cmath>
#include <vector>
#include <iomanip>
#include <random>
#include <fstream>
using namespace std;

const double PI = 3.14159265358979323846;

// Logistic Map: x_{n+1} = r * x_n * (1 - x_n)
double logistic_map(double x, double r) {
    return r * x * (1.0 - x);
}

// 计算 Lyapunov 指数 (λ = lim_{n->∞} (1/n) Σ log|dx_{n}/dx_0|)
double lyapunov(double r, int steps = 5000) {
    double x = 0.5;  // 初始条件
    double lambda = 0.0;
    for (int i = 0; i < steps; i++) {
        double dx = r * (1.0 - 2.0 * x);  // logistic map 导数
        if (abs(dx) < 1e-10) return 0.0;  // 避免 log(0)
        lambda += log(abs(dx));
        x = logistic_map(x, r);
    }
    return lambda / steps;
}

// 主混沌 PRNG
class ChaosPRNG {
private:
    double r;
    double x;
    int count;
    static constexpr int BURN_IN = 1000;

public:
    ChaosPRNG(double seed_r = 3.99, double seed_x = 0.711827) : r(seed_r), x(seed_x), count(0) {
        // Burn-in: 让轨道进入混沌吸引子
        for (int i = 0; i < BURN_IN; i++) x = logistic_map(x, r);
    }
    
    // 从混沌轨道提取均匀分布随机数 (Biarapp: 混沌 → 均匀)
    double next() {
        x = logistic_map(x, r);
        count++;
        // Tent map 变换使输出更均匀
        return abs(sin(PI * x));
    }
    
    double uniform() { return next(); }
    int range(int lo, int hi) { return lo + int(next() * (hi - lo)); }
    double exponential(double lambda) { return -log(next()) / lambda; }
    
    void perturb() { x += (next() - 0.5) * 1e-8; }  // 蝴蝶效应：微扰
    int getCount() const { return count; }
};

// 分形维数计算 (Box-counting)
double box_counting_dim(const vector<pair<double,double>>& pts, int grids = 100) {
    vector<int> counts;
    double min_x = 0, max_x = 1, min_y = 0, max_y = 1;
    for (double eps = 0.01; eps <= 0.1; eps += 0.01) {
        int n = 0;
        for (auto [x, y] : pts) {
            int gx = int((x - min_x) / eps);
            int gy = int((y - min_y) / eps);
            if (gx >= 0 && gx < grids && gy >= 0 && gy < grids) n++;
        }
        if (n > 0) counts.push_back(n);
    }
    if (counts.size() < 2) return 0;
    // D = lim_{eps->0} log(N) / log(1/eps)
    double sum1 = 0, sum2 = 0, sum3 = 0, sum4 = 0;
    for (size_t i = 0; i < counts.size(); i++) {
        double e = 0.01 * (i + 1);
        sum1 += log(max(counts[i], 1)) * log(1.0/e);
        sum2 += log(max(counts[i], 1));
        sum3 += log(1.0/e);
        sum4 += log(1.0/e) * log(1.0/e);
    }
    double n = counts.size();
    return (n * sum1 - sum2 * sum3 / n) / (n * sum4 - sum3 * sum3 / n);
}

int main() {
    cout << "=== 🦋 Chaos PRNG - 混沌伪随机数生成器 ===" << endl;
    cout << "一只蝴蝶在巴西扇动翅膀..." << endl << endl;
    
    // 1. Lyapunov 指数谱
    cout << "【1】Lyapunov 指数谱 (混沌诊断)" << endl;
    cout << "  r<3.57: 周期 | r=3.57~4: 混沌 | λ>0: 敏感依赖" << endl;
    for (double r = 3.5; r <= 4.0; r += 0.05) {
        double lam = lyapunov(r);
        string bar(50, ' ');
        int pos = int((lam + 2) / 2 * 50);
        if (pos >= 0 && pos < 50) bar[pos] = '*';
        cout << "  r=" << fixed << setprecision(2) << r 
             << " λ=" << setprecision(4) << lam << " |" << bar << "|" << endl;
    }
    
    // 2. 蝴蝶效应演示
    cout << "\n【2】蝴蝶效应: 10^-8 的差距" << endl;
    ChaosPRNG a(3.99, 0.5), b(3.99, 0.50000001);
    cout << "  初始差: 0.00000001" << endl;
    cout << "  轨道A          轨道B          差值" << endl;
    for (int i = 1; i <= 20; i++) {
        for (int j = 0; j < 50; j++) { a.next(); b.next(); }
        double va = a.next(), vb = b.next();
        cout << "  " << fixed << setprecision(8) << va << "  " << vb << "  " 
             << scientific << abs(va - vb) << endl;
    }
    
    // 3. 生成混沌随机数
    cout << "\n【3】混沌随机数序列 (r=3.99, 高度混沌)" << endl;
    ChaosPRNG rng;
    cout << "  均匀分布[0,1]: ";
    for (int i = 0; i < 8; i++) cout << fixed << setprecision(5) << rng.uniform() << " ";
    cout << endl;
    
    ChaosPRNG rng2(3.99, 0.123456);
    cout << "  不同种子: ";
    for (int i = 0; i < 8; i++) cout << fixed << setprecision(5) << rng2.uniform() << " ";
    cout << endl;
    
    // 4. 混沌序列相关性 → 分形维数
    cout << "\n【4】混沌轨道可视化数据" << endl;
    vector<pair<double,double>> orbit;
    ChaosPRNG vis;
    for (int i = 0; i < 2000; i++) vis.next();
    for (int i = 0; i < 2000; i++) {
        double x = vis.next();
        orbit.push_back({x, sin(x * 10)});  // 相空间
    }
    double dim = box_counting_dim(orbit);
    cout << "  混沌轨道点数: " << orbit.size() << endl;
    cout << "  盒维数 ≈ " << fixed << setprecision(3) << dim << " (混沌吸引子维度)" << endl;
    
    // 5. 实际应用: 游戏地图种子
    cout << "\n【5】游戏应用: 混沌世界种子" << endl;
    ChaosPRNG world(3.99, 0.314159);
    vector<string> biomes = {"森林","沙漠","海洋","火山","冰川","沼泽"};
    cout << "  世界A (种子=π):" << endl;
    for (int i = 0; i < 6; i++) 
        cout << "    区块" << i << ": " << biomes[world.range(0, biomes.size())] 
             << " (矿石=" << world.range(1,100) << ")" << endl;
    
    ChaosPRNG world2(3.99, 0.314160);  // π+0.000001
    cout << "  世界B (种子=π+10^-6):" << endl;
    for (int i = 0; i < 6; i++)
        cout << "    区块" << i << ": " << biomes[world2.range(0, biomes.size())]
             << " (矿石=" << world2.range(1,100) << ")" << endl;
    
    cout << "\n🦋 混沌的终点是秩序，分形的深处是简单。" << endl;
    return 0;
}
