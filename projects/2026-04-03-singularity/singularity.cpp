/**
 * 蝴蝶效应·奇点探索
 * Butterfly Effect - Singularity Explorer (Lorenz Attractor)
 * 
 * 哲学: "一只蝴蝶扇动翅膀，可以引发一场龙卷风"
 *       初始条件的0.0001差异，如何被非线性系统无限放大？
 *       洛伦兹吸引子：确定性的混沌
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <iomanip>
#include <random>

using namespace std;

struct Vec3 { double x, y, z; };

int main() {
    const double dt = 0.01;
    const int steps = 2000;
    const double sigma = 10.0, rho = 28.0, beta = 8.0/3.0;
    
    // 两个系统，初始差异 0.0001
    Vec3 s1 = {1.0, 1.0, 1.0};
    Vec3 s2 = {1.0001, 1.0, 1.0};  // 只有x相差0.0001
    
    vector<Vec3> t1, t2;
    double max_div = 0.0;
    int div_step = -1;
    
    for (int i = 0; i < steps; i++) {
        t1.push_back(s1);
        t2.push_back(s2);
        
        double dx1 = sigma * (s1.y - s1.x);
        double dy1 = (s1.x * (rho - s1.z)) - s1.y;
        double dz1 = (s1.x * s1.y) - (beta * s1.z);
        s1.x += dx1 * dt; s1.y += dy1 * dt; s1.z += dz1 * dt;
        
        double dx2 = sigma * (s2.y - s2.x);
        double dy2 = (s2.x * (rho - s2.z)) - s2.y;
        double dz2 = (s2.x * s2.y) - (beta * s2.z);
        s2.x += dx2 * dt; s2.y += dy2 * dt; s2.z += dz2 * dt;
        
        double div = sqrt(pow(s2.x-s1.x,2) + pow(s2.y-s1.y,2) + pow(s2.z-s1.z,2));
        if (div > max_div) { max_div = div; div_step = i; }
    }
    
    double final_div = sqrt(pow(s2.x-s1.x,2) + pow(s2.y-s1.y,2) + pow(s2.z-s1.z,2));
    
    cout << "\n╔══════════════════════════════════════════════════════════╗" << endl;
    cout << "║      🦋 蝴蝶效应·奇点探索  SINGULARITY EXPLORER       ║" << endl;
    cout << "╠══════════════════════════════════════════════════════════╣" << endl;
    cout << "║  Lorenz Attractor (sigma=10, rho=28, beta=8/3)        ║" << endl;
    cout << "║  初始差异: dx = 0.0001                                 ║" << endl;
    cout << "║  模拟: " << steps << " 步 (t=" << steps*dt << ")                          ║" << endl;
    cout << "║  最终发散: " << scientific << final_div << "                          ║" << endl;
    cout << "║  最大发散: " << max_div << "  (step " << div_step << ")                ║" << endl;
    cout << "╠══════════════════════════════════════════════════════════╣" << endl;
    cout << "║  蝴蝶效应量化:                                        ║" << endl;
    double amp = final_div / 0.0001;
    cout << "║  放大倍数: " << amp << "x                            ║" << endl;
    cout << "╠══════════════════════════════════════════════════════════╣" << endl;
    cout << "║  轨迹采样 (每200步):                                  ║" << endl;
    for (int i = 0; i < steps; i += 200) {
        double d = sqrt(pow(t2[i].x-t1[i].x,2) + pow(t2[i].y-t1[i].y,2) + pow(t2[i].z-t1[i].z,2));
        cout << "║    t=" << (i*dt < 10 ? " " : "") << fixed << setprecision(1) << (i*dt)
             << " | sys1=(" << setprecision(2) << t1[i].x << "," << t1[i].y << "," << t1[i].z << ")"
             << " | div=" << scientific << d << "  ║" << endl;
    }
    cout << "╠══════════════════════════════════════════════════════════╣" << endl;
    cout << "║  结论: 0.0001的初始差异 → " << amp << "倍的最终差异      ║" << endl;
    cout << "║        这就是混沌：对初始条件的敏感依赖                ║" << endl;
    cout << "╚══════════════════════════════════════════════════════════╝" << endl;
    
    cout << "\n🦋 蝴蝶效应放大: " << amp << "x" << endl;
    cout << "⏱️  临界发散时间: step " << div_step << " (t=" << div_step*dt << ")" << endl;
    
    return 0;
}
