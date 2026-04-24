/**
 * ╔══════════════════════════════════════════════════════════════╗
 * ║        ECHO CASCADE  —  信息级联模拟器                       ║
 * ║   "一只蝴蝶扇动翅膀，万里之外掀起风暴"                       ║
 * ║   A single pulse propagates through a scale-free network,   ║
 * ║   amplifying into a global cascade.                          ║
 * ║                                                           ║
 * ║  Build: g++ -std=c++17 -O3 -o echo_cascade echo_cascade.cpp║
 * ║  Run:   ./echo_cascade [N=40] [K=3] [threshold=0.35]       ║
 * ╚══════════════════════════════════════════════════════════════╝
 */

#define __USE_MISC
#include <iostream>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <random>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <thread>
#include <mutex>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <sys/ioctl.h>
#include <unistd.h>

using namespace std;

// ═══════════════════════════════════════════════════════════════
//  Config
// ═══════════════════════════════════════════════════════════════
struct Config {
    int N = 40;
    int K = 3;
    double TH = 0.35;
    double DECAY = 0.92;
    double GAIN  = 2.5;
    double NOISE = 0.02;
    int AUTO_STEPS = 250;
};

Config CFG;

// ═══════════════════════════════════════════════════════════════
//  Scale-Free Network (Barabási–Albert preferential attachment)
// ═══════════════════════════════════════════════════════════════
struct Network {
    vector<vector<int>> adj;
    vector<int> degree;

    Network(int n, int k, mt19937& rng) {
        adj.assign(n, {});
        degree.assign(n, 0);

        if (n <= 1) return;

        // Start with 2 connected nodes
        adj[0].push_back(1);
        adj[1].push_back(0);
        degree[0] = degree[1] = 1;

        for (int i = 2; i < n; i++) {
            int m_i = min(k, i);
            vector<double> prob(i);
            double sum = 0;
            for (int j = 0; j < i; j++) {
                prob[j] = degree[j] + 1.0;
                sum += prob[j];
            }
            for (int j = 0; j < i; j++) prob[j] /= sum;

            uniform_real_distribution<double> d(0.0, 1.0);
            for (int e = 0; e < m_i; e++) {
                double r = d(rng);
                int t = 0;
                double acc = 0;
                for (int j = 0; j < i; j++) {
                    acc += prob[j];
                    if (r <= acc) { t = j; break; }
                    t = j;
                }
                adj[i].push_back(t);
                adj[t].push_back(i);
                degree[i]++; degree[t]++;
            }
        }
    }

    vector<double> step(const vector<double>& activation, mt19937& rng) {
        vector<double> next(activation.size(), 0.0);
        uniform_real_distribution<double> noise(0.0, CFG.NOISE);

        for (int u = 0; u < (int)adj.size(); u++) {
            double received = 0.0;
            if (!adj[u].empty()) {
                for (int v : adj[u]) {
                    if (activation[v] > CFG.TH * 0.5) {
                        received += activation[v] * (0.7 + 0.6 * noise(rng));
                    }
                }
                received /= adj[u].size();
            }
            double sig = 1.0 / (1.0 + exp(-CFG.GAIN * (received - CFG.TH)));
            next[u] = sig * 0.9 + activation[u] * CFG.DECAY;
            next[u] = max(0.0, min(1.0, next[u]));
        }
        return next;
    }

    int hub() const {
        int h = 0;
        for (int i = 1; i < (int)degree.size(); i++)
            if (degree[i] > degree[h]) h = i;
        return h;
    }

    int avg_degree() const {
        long sum = 0;
        for (int d : degree) sum += d;
        return (int)(sum / max(1, (int)degree.size()));
    }
};

// ═══════════════════════════════════════════════════════════════
//  Statistics
// ═══════════════════════════════════════════════════════════════
struct Stats {
    double peak_activation = 0.0;
    int peak_step = 0;
    int total_triggered = 0;
    int steps_to_half = -1;
    int step_of_first = -1;

    void update(const vector<double>& act, int step, int n) {
        double peak = *max_element(act.begin(), act.end());
        if (peak > peak_activation) {
            peak_activation = peak;
            peak_step = step;
        }
        int triggered = 0, first_active = -1;
        for (int i = 0; i < n; i++) {
            if (act[i] > 0.7) {
                triggered++;
                if (first_active < 0) first_active = i;
            }
        }
        if (triggered > total_triggered) total_triggered = triggered;
        if (steps_to_half < 0 && triggered >= n/2) steps_to_half = step;
        if (step_of_first < 0 && triggered > 0) step_of_first = step;
    }

    void print() const {
        cout << "\n  Cascade Results:\n";
        cout << "    Peak activation: " << fixed << setprecision(3)
             << peak_activation << " @ step " << peak_step << "\n";
        cout << "    Total triggered: " << total_triggered << "\n";
        cout << "    Steps to 50%:    "
             << (steps_to_half < 0 ? "N/A" : to_string(steps_to_half)) << "\n";
        cout << "    First reaction:  step "
             << (step_of_first < 0 ? "N/A" : to_string(step_of_first)) << "\n";
    }
};

// ═══════════════════════════════════════════════════════════════
//  Terminal helpers
// ═══════════════════════════════════════════════════════════════
inline void cls()          { cout << "\033[2J\033[H"; cout.flush(); }
inline void gotoxy(int y, int x)  { printf("\033[%d;%dH", y, x); fflush(stdout); }
inline void clear_line()   { printf("\033[K"); fflush(stdout); }

struct WinSize { int rows, cols; };
inline WinSize winsz() {
    WinSize w; memset(&w, 0, sizeof(w));
    ::ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
    if (w.rows <= 0) w.rows = 24;
    if (w.cols <= 0) w.cols = 80;
    return w;
}

// ═══════════════════════════════════════════════════════════════
//  ASCII Network Visualizer
// ═══════════════════════════════════════════════════════════════
void draw_network(const vector<vector<int>>& adj,
                  const vector<double>& activation,
                  const unordered_set<int>& triggered,
                  const vector<pair<int,int>>& pos,
                  int step, int pulse_node, double cascade_ratio,
                  int W, int H) {

    static vector<string> screen;
    screen.assign(H, string(W, ' '));

    // Border
    for (int x = 1; x < W-1; x++) {
        screen[0][x]     = '-';
        screen[H-1][x]   = '-';
    }
    for (int y = 1; y < H-1; y++) {
        screen[y][0]     = '|';
        screen[y][W-1]   = '|';
    }
    screen[0][0]           = '+';
    screen[0][W-1]         = '+';
    screen[H-1][0]         = '+';
    screen[H-1][W-1]       = '+';

    // Header
    if (H > 3) {
        string t = " ECHO CASCADE  step=" + to_string(step) + " ";
        for (size_t i = 0; i < t.size() && i+2 < (size_t)W; i++)
            screen[1][i+2] = t[i];
    }

    // Stats bar
    if (H > 4) {
        string s = " nodes=" + to_string(adj.size())
                 + " triggered=" + to_string((int)(cascade_ratio * adj.size())) + "/" + to_string(adj.size())
                 + " (" + to_string((int)(cascade_ratio*100)) + "%)"
                 + " pulse=#" + to_string(pulse_node);
        for (size_t i = 0; i < s.size() && i+2 < (size_t)W; i++)
            screen[2][i+2] = s[i];
    }

    // Legend
    if (H > 3) {
        string leg = " [*]Pulse  [o]Triggered  [O]Active  [.]Weak  [ ]Silent";
        for (size_t i = 0; i < leg.size() && i+2 < (size_t)W; i++)
            screen[H-3][i+2] = leg[i];
    }

    if (adj.empty() || pos.empty()) {
        cout << "\033[H";
        for (auto& row : screen) cout << row << "\n";
        fflush(stdout);
        return;
    }

    // Edges
    unordered_set<long long> drawn;
    for (int u = 0; u < (int)adj.size(); u++) {
        for (int v : adj[u]) {
            long long key = ((long long)min(u,v) << 32) | max(u,v);
            if (drawn.count(key)) continue;
            drawn.insert(key);
            int x1 = pos[u].first,  y1 = pos[u].second;
            int x2 = pos[v].first,  y2 = pos[v].second;
            int dx = abs(x2-x1), dy = abs(y2-y1);
            int sx = x1<x2 ? 1 : -1, sy = y1<y2 ? 1 : -1;
            int err = dx-dy, x = x1, y = y1;
            while (true) {
                if (y > 0 && y < H-1 && x > 0 && x < W-1) {
                    if (screen[y][x] == ' ') {
                        double a = max(activation[u], activation[v]);
                        screen[y][x] = (a > 0.7 ? '*' : a > 0.3 ? '+' : '.');
                    }
                }
                if (x == x2 && y == y2) break;
                int e2 = 2*err;
                if (e2 > -dy) { err -= dy; x += sx; }
                if (e2 <  dx) { err += dx; y += sy; }
            }
        }
    }

    // Nodes
    for (int i = 0; i < (int)adj.size(); i++) {
        int x = pos[i].first, y = pos[i].second;
        if (y <= 0 || y >= H-1 || x <= 0 || x >= W-1) continue;
        double a = activation[i];
        char ch;
        int col;
        if (i == pulse_node)              { ch = '*'; col = 33; }
        else if (triggered.count(i))       { ch = 'O'; col = 31; }
        else if (a > 0.7)                  { ch = '@'; col = 35; }
        else if (a > 0.4)                  { ch = 'o'; col = 34; }
        else if (a > 0.1)                  { ch = '.'; col = 90; }
        else                                { ch = '`'; col = 90; }
        printf("\033[%d;%dH\033[1;%dm%c\033[0m", y, x, col, ch);
    }

    // Side panel
    gotoxy(3, W + 2);
    clear_line(); printf("Step:     %d", step);
    gotoxy(4, W + 2);
    clear_line(); printf("Pulse:    node #%d", pulse_node);
    gotoxy(5, W + 2);
    clear_line(); printf("Triggered: %zu/%zu", triggered.size(), adj.size());
    gotoxy(6, W + 2);
    clear_line(); printf("Ratio:    %.1f%%", cascade_ratio * 100);

    gotoxy(H, 1);
    fflush(stdout);
}

// Circle layout
vector<pair<int,int>> circle_layout(int n, int W, int H, int margin = 5) {
    vector<pair<int,int>> pos(n);
    int cx = W/2, cy = (H-2)/2 + 2;
    int R = min(cx, cy) - margin;
    for (int i = 0; i < n; i++) {
        double ang = 2 * M_PI * i / n - M_PI/2;
        int px = cx + (int)(R * cos(ang));
        int py = cy + (int)(R * 0.55 * sin(ang));
        pos[i] = { max(2, min(W-3, px)), max(4, min(H-4, py)) };
    }
    return pos;
}

// ═══════════════════════════════════════════════════════════════
//  Main
// ═══════════════════════════════════════════════════════════════
int main(int argc, char** argv) {
    if (argc >= 2) CFG.N = max(5, atoi(argv[1]));
    if (argc >= 3) CFG.K = max(1, atoi(argv[2]));
    if (argc >= 4) CFG.TH = max(0.05, min(0.95, atof(argv[3])));

    unsigned seed = (unsigned)chrono::steady_clock::now().time_since_epoch().count();
    mt19937 rng(seed);

    cout << "\n\n";
    cout << "  \033[1;36m══════════════════════════════════════════════════════════\033[0m\n";
    cout << "  \033[1;36m  ECHO CASCADE  —  信息级联模拟器\033[0m\n";
    cout << "  \033[1;36m  蝴蝶效应 · 小扰动如何在网络中放大成大规模级联\033[0m\n";
    cout << "  \033[1;36m══════════════════════════════════════════════════════════\033[0m\n\n";

    cout << "  Building scale-free network (BA model)...\n";
    Network net(CFG.N, CFG.K, rng);

    cout << "  Nodes:        " << CFG.N << "\n";
    cout << "  Avg degree:   " << net.avg_degree() << "\n";
    cout << "  Threshold:    " << fixed << setprecision(2) << CFG.TH << "\n";
    cout << "  Hub node:     #" << net.hub() << " (degree=" << net.degree[net.hub()] << ")\n";
    cout << "  RNG seed:     " << seed << "\n\n";
    cout << "  Press \033[1m[Enter]\033[0m to inject single pulse...\n";

    string dummy;
    getline(cin, dummy);

    // ── Init ──
    vector<double> act(CFG.N, 0.0);
    int pulse_node = (int)(rng() % (size_t)CFG.N);
    act[pulse_node] = 1.0;

    unordered_set<int> triggered;
    Stats stats;

    WinSize ws = winsz();
    int W = ws.cols - 1;
    int H = ws.rows - 1;
    W = min(W, 160);
    H = min(H, 50);
    W = max(W, 50);
    H = max(H, 15);

    cout << "\033[?25l";  // hide cursor
    cout << "\033[2J\033[H";

    auto t0 = chrono::steady_clock::now();

    for (int step = 0; step < CFG.AUTO_STEPS; step++) {
        triggered.clear();
        for (int i = 0; i < CFG.N; i++)
            if (act[i] > 0.7) triggered.insert(i);

        double ratio = (double)triggered.size() / CFG.N;

        vector<pair<int,int>> pos = circle_layout(CFG.N, W, H);

        draw_network(net.adj, act, triggered, pos,
                     step, pulse_node, ratio, W, H);

        stats.update(act, step, CFG.N);

        // Cascade done?
        if (step > 8 && triggered.size() == (size_t)CFG.N) {
            gotoxy(H/2, W/2 - 10);
            printf("\033[1;33m*** TOTAL CASCADE ACHIEVED ***\033[0m");
            fflush(stdout);
            this_thread::sleep_for(chrono::seconds(2));
            break;
        }
        if (step > 5 && triggered.empty()) {
            gotoxy(H/2, W/2 - 10);
            printf("\033[90m*** NO CASCADE ***\033[0m");
            fflush(stdout);
            this_thread::sleep_for(chrono::seconds(1));
            break;
        }

        act = net.step(act, rng);
        this_thread::sleep_for(chrono::milliseconds(60));
    }

    cout << "\033[?25h";  // show cursor
    cout << "\033[2J\033[H";

    cout << "\n\n";
    cout << "  \033[1;36m══════════════════════════════════════════════════════════\033[0m\n";
    cout << "  \033[1;36m         ECHO CASCADE  —  FINAL REPORT\033[0m\n";
    cout << "  \033[1;36m══════════════════════════════════════════════════════════\033[0m\n\n";

    cout << "  \033[1;37mNetwork:\033[0m\n";
    cout << "    Nodes:         " << CFG.N << "\n";
    cout << "    Avg degree:   " << net.avg_degree() << "\n";
    cout << "    Threshold:    " << fixed << setprecision(3) << CFG.TH << "\n";
    cout << "    Hub:          node #" << net.hub()
         << " (k=" << net.degree[net.hub()] << ")\n";
    cout << "    Seed:         " << seed << "\n\n";

    cout << "  \033[1;37mCascade:\033[0m\n";
    cout << "    Peak activation: " << fixed << setprecision(3)
         << stats.peak_activation << " @ step " << stats.peak_step << "\n";
    cout << "    Total triggered: " << stats.total_triggered << "/"
         << CFG.N << " (" << fixed << setprecision(1)
         << stats.total_triggered*100.0/CFG.N << "%)\n";
    cout << "    Steps to 50%:    "
         << (stats.steps_to_half < 0 ? "N/A" : to_string(stats.steps_to_half)) << "\n";
    cout << "    First reaction:  step "
         << (stats.step_of_first < 0 ? "N/A" : to_string(stats.step_of_first)) << "\n";

    cout << "\n  \033[1;35mThe Butterfly Effect:\033[0m\n";
    cout << "  A single pulse at node #" << pulse_node << " propagated through\n";
    cout << "  a Barabasi-Albert scale-free network. Real-world cascades:\n";
    cout << "  * Social media viral content (rumors, memes)\n";
    cout << "  * Financial contagion (bank failures link to defaults)\n";
    cout << "  * Neural signal propagation (single neuron fires, cascade)\n";
    cout << "  * Power grid failure cascades\n";
    cout << "  * Epidemic spreading (patient zero)\n\n";

    cout << "  \033[90mBuild: g++ -std=c++17 -O3 -o echo_cascade echo_cascade.cpp\033[0m\n";
    cout << "  \033[90mRun:   ./echo_cascade [N] [K] [threshold]\033[0m\n\n";

    return 0;
}
