/**
 * 🦋 信念野火 | Belief Wildfire
 * 
 * 一念之间，燎原万里。
 * 
 * 蝴蝶效应：一个人的信念，如何像野火一样烧遍整个社会？
 * 
 * 模型：Galam Majority Rule (Galam, 2005)
 * 少数派在级联过程中可以反转多数派
 * 
 * github.com/kuuila/daily-2026-04-18-belief-cascade
 * C++17 | ~250行
 */

#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <thread>
#include <numeric>

using namespace std;

// ─── 终端渲染 ───────────────────────────────────────────────────────────────
const char* BELIEF_CHARS = "▒░▓█";  // 0%=空 33%=淡 66%=浓 100%=满
const char* EMPTY = " ";
const char* SPARK = "✨";
const char* FIRE = "🔥";
const char* SMOKE = "░";

// ─── 全局颜色代码 ───────────────────────────────────────────────────────────
#define C_RESET   "\033[0m"
#define C_RED     "\033[31m"
#define C_GREEN   "\033[32m"
#define C_YELLOW  "\033[33m"
#define C_BLUE    "\033[34m"
#define C_MAGENTA "\033[35m"
#define C_CYAN    "\033[36m"
#define C_BOLD    "\033[1m"
#define C_DIM     "\033[2m"

string intensity_color(double ratio) {
    if (ratio < 0.15) return C_DIM C_BLUE;
    if (ratio < 0.35) return C_CYAN;
    if (ratio < 0.55) return C_GREEN;
    if (ratio < 0.75) return C_YELLOW;
    return C_RED;
}

// ─── 信念状态 ───────────────────────────────────────────────────────────────
enum BeliefState { NONE = 0, WARM = 1, BURNING = 2 };

struct Node {
    BeliefState state = NONE;
    double conviction = 0.0;  // 信念强度 0.0~1.0
    int group_id = -1;
};

// ─── 小世界网络 (Watts-Strogatz) ─────────────────────────────────────────
vector<vector<int>> build_small_world(int N, int k, double beta, mt19937& rng) {
    vector<vector<int>> adj(N);
    // 环形最近邻连接
    for (int i = 0; i < N; i++) {
        for (int j = 1; j <= k / 2; j++) {
            int nj = (i + j) % N;
            adj[i].push_back(nj);
            adj[nj].push_back(i);
        }
    }
    // 随机重连边 (Watts-Strogatz rewiring)
    uniform_int_distribution<int> dist_node(0, N - 1);
    uniform_real_distribution<double> dist_prob(0.0, 1.0);
    for (int i = 0; i < N; i++) {
        for (int j = 1; j <= k / 2; j++) {
            int ni = (i + j) % N;
            if (dist_prob(rng) < beta) {
                // 移除这条边，重连到随机节点
                auto& ai = adj[i];
                auto& an = adj[ni];
                ai.erase(find(ai.begin(), ai.end(), ni));
                an.erase(find(an.begin(), an.end(), i));
                int target;
                int attempts = 0;
                do {
                    target = dist_node(rng);
                    attempts++;
                } while ((target == i || find(adj[i].begin(), adj[i].end(), target) != adj[i].end()) && attempts < 100);
                adj[i].push_back(target);
                adj[target].push_back(i);
            }
        }
    }
    return adj;
}

// ─── 初始化节点信念 ─────────────────────────────────────────────────────────
// 大多数人初始信念为 WARM (顺从)，少数 BURNING (异见)
void init_beliefs(vector<Node>& nodes, double initial_fire_ratio, mt19937& rng) {
    uniform_real_distribution<double> dist(0.0, 1.0);
    for (auto& n : nodes) {
        n.state = (dist(rng) < initial_fire_ratio) ? BURNING : WARM;
        n.conviction = (n.state == BURNING) ? 0.7 + 0.3 * dist(rng) : 0.3 + 0.3 * dist(rng);
    }
}

// ─── 渲染社会热力图 ───────────────────────────────────────────────────────
void render_heatmap(const vector<Node>& nodes, int width, int height, int frame) {
    cout << "\033[H";  // 光标回到左上
    int N = nodes.size();
    
    // 计算当前燃烧率
    int burning = 0, warm = 0, none = 0;
    double avg_conviction = 0;
    for (const auto& n : nodes) {
        if (n.state == BURNING) { burning++; avg_conviction += n.conviction; }
        else if (n.state == WARM) warm++;
        else none++;
    }
    double fire_ratio = burning * 1.0 / N;
    double warm_ratio = warm * 1.0 / N;
    avg_conviction = burning > 0 ? avg_conviction / burning : 0;

    // 标题
    cout << C_BOLD << C_YELLOW;
    cout << "  ════════════════════════════════════════════════════════\n";
    cout << "   🦋 信念野火 | BELIEF WILDFIRE  帧:" << setw(3) << frame << " ║ ";
    cout << "🔥 " << C_RED << fire_ratio * 100 << "%" << C_RESET << C_YELLOW << " 温暖 ";
    cout << C_BLUE << warm_ratio * 100 << "%" << C_RESET << C_YELLOW << " 沉默 ";
    cout << C_DIM << (none * 100.0 / N) << "%" << C_RESET << C_YELLOW << "\n";
    cout << "   平均信念强度: " << C_MAGENTA << avg_conviction * 100 << "%" << C_RESET;
    cout << C_YELLOW << "  │  蝴蝶翅膀: ";
    if (fire_ratio < 0.05) cout << C_CYAN << "✨ 火星微明";
    else if (fire_ratio < 0.2) cout << C_YELLOW << "🔥 野火初现";
    else if (fire_ratio < 0.5) cout << C_RED << "🔥🔥 燎原之势";
    else cout << C_RED << C_BOLD << "🔥🔥🔥 全民觉醒";
    cout << C_YELLOW << "\n";
    cout << "  ════════════════════════════════════════════════════════\n" << C_RESET;
    
    // 热力图网格
    int cell_w = max(1, 80 / width);
    for (int row = 0; row < height; row++) {
        cout << C_YELLOW << "  │" << C_RESET << " ";
        for (int col = 0; col < width; col++) {
            int idx = row * width + col;
            if (idx >= N) break;
            const Node& n = nodes[idx];
            string color;
            if (n.state == BURNING) {
                color = intensity_color(n.conviction);
                int intensity = static_cast<int>(n.conviction * 4);
                cout << color << BELIEF_CHARS[3] << C_RESET;
            } else if (n.state == WARM) {
                cout << C_DIM << "░" << C_RESET;
            } else {
                cout << C_DIM << "·" << C_RESET;
            }
        }
        cout << C_YELLOW << " │" << C_RESET;
        
        // 右侧统计
        if (row == 0) cout << C_CYAN << "  图例:" << C_RESET;
        else if (row == 1) cout << C_RED << "  █ 燃烧(异见)" << C_RESET;
        else if (row == 2) cout << C_DIM << "  ░ 温暖(顺从)" << C_RESET;
        else if (row == 3) cout << C_DIM << "  · 沉默(旁观)" << C_RESET;
        else if (row == height - 2) cout << C_MAGENTA << "  规模: " << N << "人" << C_RESET;
        else if (row == height - 1) cout << C_BLUE << "  β=" << (width < 30 ? "0.10" : "0.30") << C_RESET;
        cout << "\n";
    }
    cout << "\n";
}

// ─── 渲染时序图（信念比例随时间变化）────────────────────────────────────────
void render_timeline(const vector<double>& fire_history, const vector<double>& warm_history, int W) {
    const int H = 8;
    cout << C_BOLD << C_CYAN << "\n  📈 信念演化时序图 (最近" << W << "帧)" << C_RESET << "\n";
    cout << "  " << string(W, '-') << "\n";
    
    for (int h = H - 1; h >= 0; h--) {
        double threshold = h * 1.0 / H;
        cout << C_DIM << setw(3) << static_cast<int>(threshold * 100) << "% " << C_RESET;
        for (size_t i = 0; i < fire_history.size(); i++) {
            double f = fire_history[i];
            if (f >= threshold) {
                double intensity = (f - threshold) * H;
                if (intensity > 0.75) cout << C_RED << C_BOLD << "█" << C_RESET;
                else if (intensity > 0.5) cout << C_RED << "▓" << C_RESET;
                else if (intensity > 0.25) cout << C_YELLOW << "▒" << C_RESET;
                else cout << C_DIM << "░" << C_RESET;
            } else {
                cout << " ";
            }
        }
        cout << "\n";
    }
    cout << "  " << string(W, '-') << "\n";
    cout << C_DIM << "    0                              →          " << W << " 帧\n" << C_RESET;
}

// ─── Galam 级联步骤 (单步) ─────────────────────────────────────────────────
// 信念更新：随机分组，多数决
// 关键：少数坚定者可以在小组中翻盘
void galam_step(vector<Node>& nodes, const vector<vector<int>>& adj, mt19937& rng,
                double conviction_threshold, int group_size) {
    int N = nodes.size();
    vector<BeliefState> new_state(N);
    vector<double> new_conv(N);
    
    // 每个节点同时更新（同步CA风格 + 随机扰动）
    for (int i = 0; i < N; i++) {
        const Node& me = nodes[i];
        
        // 收集邻居状态
        vector<pair<BeliefState, double>> group;
        group.reserve(group_size);
        group.push_back({me.state, me.conviction});
        
        const auto& neighbors = adj[i];
        // 随机选 group_size-1 个邻居
        vector<int> idx(neighbors.size());
        iota(idx.begin(), idx.end(), 0);
        shuffle(idx.begin(), idx.end(), rng);
        
        for (int j = 0; j < min(group_size - 1, (int)neighbors.size()); j++) {
            const Node& nb = nodes[neighbors[idx[j]]];
            group.push_back({nb.state, nb.conviction});
        }
        
        // 多数决（信念强度加权）
        double warm_votes = 0, burning_votes = 0;
        for (const auto& g : group) {
            if (g.first == BURNING) warm_votes += g.second;
            else if (g.first == WARM) warm_votes += g.second;
        }
        
        double burn_votes = 0;
        for (const auto& g : group) {
            if (g.first == BURNING) burn_votes += g.second;
        }
        
        // 少数派反转逻辑：burning比例足够高时，温暖者会被"感染"
        double burning_ratio = burn_votes / (warm_votes + burn_votes + 1e-9);
        uniform_real_distribution<double> dist01(0.0, 1.0);
        
        if (burning_ratio > conviction_threshold) {
            // 燃烧者足够多 → 感染温暖者
            new_state[i] = BURNING;
            new_conv[i] = min(1.0, me.conviction + 0.15);
        } else if (burning_ratio > 0.2 && dist01(rng) < 0.05) {
            // 临界少数 → 随机动摇（混沌临界点）
            new_state[i] = BURNING;
            new_conv[i] = min(1.0, me.conviction + 0.05);
        } else if (burning_ratio < 0.05 && me.state == BURNING && dist01(rng) < 0.02) {
            // 极少数燃烧者 → 可能熄灭（异见者被压制）
            new_state[i] = WARM;
            new_conv[i] = max(0.0, me.conviction - 0.1);
        } else {
            // 维持原状
            new_state[i] = me.state;
            new_conv[i] = me.conviction;
        }
        
        // 燃烧者信念缓慢增强（"邪教效应"——越信越深）
        if (new_state[i] == BURNING && me.state == BURNING) {
            new_conv[i] = min(1.0, me.conviction + 0.01);
        }
        // 温暖者被包围时信念减弱
        if (new_state[i] == WARM && me.state == WARM) {
            int burning_neighbors = 0;
            for (int nb : neighbors) {
                if (nodes[nb].state == BURNING) burning_neighbors++;
            }
            if (burning_neighbors > (int)neighbors.size() * 0.6) {
                new_conv[i] = max(0.0, me.conviction - 0.05);
                if (new_conv[i] < 0.2) new_state[i] = NONE;  // 放弃
            }
        }
    }
    
    // 应用更新
    for (int i = 0; i < N; i++) {
        nodes[i].state = new_state[i];
        nodes[i].conviction = new_conv[i];
    }
}

// ─── 蝴蝶翅膀：施加微扰 ────────────────────────────────────────────────────
void apply_butterfly(vector<Node>& nodes, mt19937& rng, double ratio) {
    uniform_int_distribution<int> dist_node(0, (int)nodes.size() - 1);
    unordered_set<int> touched;
    int N = nodes.size();
    int target = static_cast<int>(N * ratio);
    
    // 只扰动目标数量的节点
    for (int i = 0; i < target; i++) {
        int idx = dist_node(rng);
        if (touched.count(idx)) continue;
        touched.insert(idx);
        nodes[idx].state = BURNING;
        nodes[idx].conviction = 0.85 + 0.14 * (i % 10) / 10.0;
    }
    
    cout << C_BOLD << C_RED << "\n  🦋 蝴蝶翅膀落下！";
    cout << C_YELLOW << " " << target << " 个火种被点燃..." << C_RESET << "\n";
}

// ─── 主循环 ─────────────────────────────────────────────────────────────────
int main(int argc, char* argv[]) {
    cout << "\033[2J\033[H";
    cout << C_BOLD << C_MAGENTA;
    cout << "\n";
    cout << "  ╔═══════════════════════════════════════════════════════╗\n";
    cout << "  ║                                                       ║\n";
    cout << "  ║   🦋 信念野火 | BELIEF WILDFIRE                        ║\n";
    cout << "  ║   一念之间，燎原万里。                                 ║\n";
    cout << "  ║                                                       ║\n";
    cout << "  ║   蝴蝶效应：一个异见者，如何改变整个社会？             ║\n";
    cout << "  ║   模型：Galam Majority Rule + Small-World Network     ║\n";
    cout << "  ║                                                       ║\n";
    cout << "  ╚═══════════════════════════════════════════════════════╝\n";
    cout << C_RESET;
    
    // ─── 参数配置 ─────────────────────────────────────────────────────────
    int N = 400;           // 社会节点数 (可以是完全平方数)
    int width = 40;        // 热力图宽度
    int height = 10;       // 热力图高度
    double beta = 0.15;    // 小世界网络重连概率
    int k = 6;              // 每个节点的邻居数(偶数)
    int group_size = 3;     // Galam 小组规模
    double conviction_thresh = 0.35;  // 感染阈值
    int max_frames = 200;
    
    // 解析命令行参数
    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        if (arg == "-n") N = stoi(argv[++i]);
        else if (arg == "-b") beta = stod(argv[++i]);
        else if (arg == "-g") group_size = stoi(argv[++i]);
        else if (arg == "-t") conviction_thresh = stod(argv[++i]);
        else if (arg == "-f") max_frames = stoi(argv[++i]);
    }
    
    height = max(1, N / width);
    N = width * height;  // 确保N是整倍数
    
    // ─── 初始化 ───────────────────────────────────────────────────────────
    mt19937 rng(chrono::steady_clock::now().time_since_epoch().count());
    auto adj = build_small_world(N, k, beta, rng);
    vector<Node> nodes(N);
    
    // 初始只有 2% 的人是异见者 (蝴蝶翅膀)
    init_beliefs(nodes, 0.02, rng);
    
    // 历史记录
    vector<double> fire_history, warm_history;
    
    // ─── 演示1：自动演化，观察级联 ─────────────────────────────────────────
    cout << C_CYAN << "\n  ▶ 阶段一：自动演化观察（无外部干预）" << C_RESET << "\n";
    cout << C_DIM << "  初始状态：2% 异见者（火种）... \n\n" << C_RESET;
    
    this_thread::sleep_for(chrono::milliseconds(500));
    
    for (int frame = 0; frame < max_frames; frame++) {
        // 统计
        int burning = 0, warm = 0;
        for (const auto& n : nodes) {
            if (n.state == BURNING) burning++;
            else if (n.state == WARM) warm++;
        }
        fire_history.push_back(burning * 1.0 / N);
        warm_history.push_back(warm * 1.0 / N);
        
        render_heatmap(nodes, width, height, frame);
        
        // 前20帧自动演化，之后暂停让用户观察
        if (frame < 20) {
            galam_step(nodes, adj, rng, conviction_thresh, group_size);
            this_thread::sleep_for(chrono::milliseconds(80));
        } else {
            break;  // 暂停，等待用户按键
        }
    }
    
    // ─── 等待用户交互 ────────────────────────────────────────────────────
    cout << C_YELLOW << "\n  ⏸ 按 ENTER 继续演化，或输入数字触发蝴蝶翅膀..." << C_RESET << "\n";
    cout << "  选项:\n";
    cout << "  [ENTER]  继续自动演化\n";
    cout << "  [0-9]    在该%节点上点燃异见火种\n";
    cout << "  [r]      重置社会\n";
    cout << "  [t]      显示时序图\n";
    cout << "  [q]      退出\n";
    cout << "\n  > " << flush;
    
    string input;
    getline(cin, input);
    
    while (true) {
        if (input == "q" || input == "Q") break;
        
        if (input == "r" || input == "R") {
            // 重置
            init_beliefs(nodes, 0.02, rng);
            fire_history.clear();
            warm_history.clear();
            cout << C_GREEN << "  社会已重置，信念回归初始 2% 异见者...\n" << C_RESET;
        } else if (input == "t" || input == "T") {
            // 时序图
            render_timeline(fire_history, warm_history, (int)fire_history.size());
            cout << "\n  按 [ENTER] 继续演化，或 [q] 退出\n > " << flush;
            getline(cin, input);
            if (input == "q" || input == "Q") break;
            continue;
        } else if (!input.empty() && isdigit(input[0])) {
            // 蝴蝶翅膀：点燃指定比例的节点
            double ratio = min(1.0, stod(input) / 100.0);
            apply_butterfly(nodes, rng, ratio);
        }
        
        // 继续演化
        for (int frame = 0; frame < 15; frame++) {
            int burning = 0, warm = 0;
            for (const auto& n : nodes) {
                if (n.state == BURNING) burning++;
                else if (n.state == WARM) warm++;
            }
            fire_history.push_back(burning * 1.0 / N);
            warm_history.push_back(warm * 1.0 / N);
            
            render_heatmap(nodes, width, height, frame);
            
            // 观察临界点：信念比例变化
            if (fire_history.size() > 2) {
                double delta = fire_history.back() - fire_history[fire_history.size() - 2];
                if (delta > 0.05) {
                    cout << C_RED << C_BOLD << "  ⚡ 临界突破！ +" << (delta * 100) << "% 异见者！" << C_RESET << "\n";
                }
            }
            
            galam_step(nodes, adj, rng, conviction_thresh, group_size);
            this_thread::sleep_for(chrono::milliseconds(120));
        }
        
        cout << C_YELLOW << "\n  ⏸ 按 [ENTER] 继续，[0-9] 点燃火种，[r] 重置，[t] 时序图，[q] 退出\n > " << flush;
        getline(cin, input);
        if (input == "q" || input == "Q") break;
        if (input.empty()) continue;
        
        if (isdigit(input[0])) {
            double ratio = min(1.0, stod(input) / 100.0);
            apply_butterfly(nodes, rng, ratio);
            getline(cin, input);
            if (input == "q" || input == "Q") break;
        }
    }
    
    // 最终统计
    cout << "\n";
    cout << C_BOLD << C_CYAN << "  ═══════════════════════════════════════════\n";
    cout << "  📊 最终社会状态报告\n";
    cout << "  ═══════════════════════════════════════════\n" << C_RESET;
    
    int burning = 0, warm = 0, none = 0;
    for (const auto& n : nodes) {
        if (n.state == BURNING) burning++;
        else if (n.state == WARM) warm++;
        else none++;
    }
    cout << "  🔥 异见者(燃烧): " << C_RED << burning << "人 (" << (burning * 100 / N) << "%)\n" << C_RESET;
    cout << "  🟡 顺从者(温暖): " << C_YELLOW << warm << "人 (" << (warm * 100 / N) << "%)\n" << C_RESET;
    cout << "  ⚪ 旁观者(沉默): " << C_DIM << none << "人 (" << (none * 100 / N) << "%)\n" << C_RESET;
    cout << "  📈 历史峰值: " << C_MAGENTA << *max_element(fire_history.begin(), fire_history.end()) * 100 << "%\n" << C_RESET;
    
    if (burning > N * 0.5) {
        cout << C_RED << C_BOLD << "\n  🌟 全民觉醒！少数异见者成功翻转了多数派！\n" << C_RESET;
        cout << C_DIM << "  （这就是蝴蝶效应的社会版——一个人的信念，可以燎原）\n" << C_RESET;
    } else if (burning > N * 0.1) {
        cout << C_YELLOW << "\n  📣 异见在蔓延，但尚未突破临界点...\n" << C_RESET;
    } else {
        cout << C_DIM << "\n  沉默的大多数，异见被压制...\n" << C_RESET;
        cout << C_DIM << "  （有时候蝴蝶翅膀扇不动野火，需要更多火种）\n" << C_RESET;
    }
    
    cout << C_CYAN << "\n  github.com/kuuila/daily-2026-04-18-belief-cascade\n" << C_RESET;
    cout << C_DIM << "  一行代码改变世界，用最小杠杆撬动整个世界 🦋\n\n" << C_RESET;
    
    return 0;
}
