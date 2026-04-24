/**
 * Kuramoto Model: Coupled Oscillator Sync Visualizer
 * RK4 integration + ASCII viz. Demonstrates butterfly effect at critical coupling.
 * dtheta_i/dt = omega_i + (K/N)*Sum sin(theta_j - theta_i)
 */
#include <iostream>
#include <vector>
#include <cmath>
#include <random>
#include <iomanip>
#include <algorithm>
#include <numeric>
#define PI 3.14159265358979323846

struct Osc { double theta, omega; };

class Kuramoto {
public:
    int N; double K; std::vector<Osc> oscs; std::mt19937 rng;
    Kuramoto(int n, double k, unsigned seed=42) : N(n), K(k), oscs(n), rng(seed) {
        std::uniform_real_distribution<double> f(0.5, 1.5), p(0, 2*PI);
        for (auto& o : oscs) { o.omega = f(rng); o.theta = p(rng); }
    }
    double didt(int i, const std::vector<double>& t) {
        double s = 0; for (int j = 0; j < N; j++) if (i!=j) s += sin(t[j]-t[i]);
        return oscs[i].omega + (K/N)*s;
    }
    void step(double dt) {
        std::vector<double> t(N), k1(N), k2(N), k3(N), k4(N), tmp(N);
        for (int i=0;i<N;i++) t[i]=oscs[i].theta;
        for (int i=0;i<N;i++) k1[i]=didt(i,t);
        for (int i=0;i<N;i++) tmp[i]=t[i]+0.5*dt*k1[i];
        for (int i=0;i<N;i++) k2[i]=didt(i,tmp);
        for (int i=0;i<N;i++) tmp[i]=t[i]+0.5*dt*k2[i];
        for (int i=0;i<N;i++) k3[i]=didt(i,tmp);
        for (int i=0;i<N;i++) tmp[i]=t[i]+dt*k3[i];
        for (int i=0;i<N;i++) k4[i]=didt(i,tmp);
        for (int i=0;i<N;i++) {
            oscs[i].theta += (dt/6)*(k1[i]+2*k2[i]+2*k3[i]+k4[i]);
            while (oscs[i].theta>PI) oscs[i].theta-=2*PI;
            while (oscs[i].theta<-PI) oscs[i].theta+=2*PI;
        }
    }
    double order() const {
        double cx=0,cy=0;
        for (auto& o: oscs) { cx+=cos(o.theta); cy+=sin(o.theta); }
        return std::sqrt(cx*cx+cy*cy)/N;
    }
    void perturb(int i, double e) { if(i>=0&&i<N) oscs[i].theta+=e; }
    std::vector<double> phases() const {
        std::vector<double> p(N);
        for(int i=0;i<N;i++) p[i]=(oscs[i].theta+PI)/(2*PI);
        return p;
    }
};

void viz(const Kuramoto& km, double r, int W=60) {
    std::cout << "\033[2J\033[H";
    std::cout << "+" << std::string(W,'=') << "+\n";
    std::cout << "| Kuramoto: Coupled Oscillator Sync    |\n";
    std::cout << "+" << std::string(W,'=') << "+\n";
    int bw=W-22, f=static_cast<int>(r*bw);
    std::cout << "| Order: [";
    for(int i=0;i<bw;i++) std::cout << (i<f ? (r>.7?'#':r>.4?'+':'.') : ' ');
    std::cout << "] " << std::fixed << std::setprecision(3) << r << " |\n";
    std::cout << "| K=" << std::setw(6) << km.K << " N=" << km.N << "                  |\n";
    std::cout << "+" << std::string(W,'=') << "+\n";
    auto ph = km.phases();
    int B=36; std::vector<int> h(B,0);
    for(double p:ph){ int b=std::min(B-1,static_cast<int>(p*B)); h[b]++; }
    int mx=*std::max_element(h.begin(),h.end());
    std::cout << "| Phase histogram (0 -> 2pi):         |\n";
    for(int row=8;row>=0;row--){ std::cout<<"| "; for(int b=0;b<B;b++){
        int t=mx>0?row*mx/9:0; std::cout << (h[b]>t?'*':' '); } std::cout << " |\n"; }
    std::cout << "| 0                               2pi |\n";
    std::cout << "+" << std::string(W,'=') << "+\n";
    // Circle viz
    int R=6; std::vector<std::string> C(2*R+1,std::string(2*R+1,' '));
    std::vector<std::vector<char>> D(2*R+1,std::vector<char>(2*R+1,' '));
    for(double p:ph){ int x=static_cast<int>(round(R+R*cos(p)));
        int y=static_cast<int>(round(R+R*sin(p)));
        if(x>=0&&x<=2*R&&y>=0&&y<=2*R) D[y][x]='*'; }
    for(double a=0;a<2*PI;a+=0.2){ int x=static_cast<int>(round(R+R*cos(a)));
        int y=static_cast<int>(round(R+R*sin(a)));
        if(x>=0&&x<=2*R&&y>=0&&y<=2*R) C[y][x]='o'; }
    for(int y=0;y<=2*R;y++) for(int x=0;x<=2*R;x++)
        if(D[y][x]=='*') C[y][x]='*';
    for(auto& r:C) std::cout << "|    " << r << " |\n";
    std::cout << "+" << std::string(W,'=') << "+\n";
}

int main() {
    std::cout << "\n  [BUTTERFLY EFFECT] Kuramoto Model Demo\n";
    std::cout << "  Multiple oscillators sync at critical coupling Kc.\n";
    std::cout << "  At Kc, a tiny perturbation triggers global sync!\n\n";
    const int N=32, STEPS=250; const double DT=0.05;
    // Phase 1: low K
    std::cout << "  [1] K=0.3 -- disorder\n";
    Kuramoto km1(N,0.3); for(int s=0;s<STEPS;s++) km1.step(DT);
    double r1=km1.order(); viz(km1,r1);
    std::cout << "\n  r=" << std::fixed << std::setprecision(3) << r1 << "  Press Enter...\n"; std::getchar();
    // Phase 2: medium K
    std::cout << "  [2] K=1.5 -- partial sync\n";
    Kuramoto km2(N,1.5); for(int s=0;s<STEPS;s++) km2.step(DT);
    double r2=km2.order(); viz(km2,r2);
    std::cout << "\n  r=" << std::fixed << std::setprecision(3) << r2 << "  Press Enter...\n"; std::getchar();
    // Phase 3: critical K + butterfly
    std::cout << "  [3] K=2.0 critical + butterfly perturbation\n";
    Kuramoto km3(N,2.0);
    for(int s=0;s<STEPS/2;s++) km3.step(DT);
    double rb=km3.order();
    std::cout << "  Before butterfly: r=" << std::fixed << std::setprecision(4) << rb << "\n";
    viz(km3,rb);
    std::cout << "\n  >> Butterfly lands on osc #15: +0.01 rad perturbation!\n";
    km3.perturb(15, 0.01);
    for(int s=STEPS/2;s<STEPS;s++) km3.step(DT);
    double ra=km3.order();
    std::cout << "  After butterfly:  r=" << std::fixed << std::setprecision(4) << ra << "\n";
    viz(km3,ra);
    std::cout << "\n  [BUTTERFLY EFFECT] +0.01 -> r jumped from " << std::fixed << std::setprecision(3)
              << rb << " to " << ra << "\n";
    // K sweep
    std::cout << "\n  K sweep (0->3):\n   K    r    State\n  ---------------\n";
    for(double k=0;k<=3;k+=0.3){
        Kuramoto km(N,k); for(int s=0;s<STEPS;s++) km.step(DT);
        double r=km.order();
        std::cout << "  " << std::setw(4) << std::fixed << std::setprecision(1) << k
                  << "  " << std::setw(5) << std::setprecision(3) << r
                  << "  " << (r<.3?"CHAOS":r<.6?"TRANS":"SYNC") << "\n";
    }
    std::cout << "\n  Done! At critical K, tiny changes trigger global phase transition.\n\n";
    return 0;
}
