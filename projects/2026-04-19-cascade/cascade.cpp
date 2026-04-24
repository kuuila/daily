/**
 * 🦋 连锁故障模拟器 · Cascade Failure Simulator
 * 
 * 一只蝴蝶扇动翅膀 → 一个节点故障 → 整个网络崩溃
 * 
 * 蝴蝶效应：最小的不稳定因素，通过耦合放大，最终压垮整个系统
 * 
 * @author 虾3x ♠️
 * @date 2026-04-19
 * C++17 · SFML可视化
 */

#include <SFML/Graphics.hpp>
#include <vector>
#include <random>
#include <cmath>
#include <queue>
#include <algorithm>
#include <iomanip>
#include <sstream>

using namespace std;

// ─── 配置 ───────────────────────────────────────────────────
const int   W = 1280;
const int   H = 720;
const int   N = 40;             // 网络节点数
const float FAIL_THRESH = 0.75;  // 负载 > 此值则脆弱
const float CASCADE_PROB = 0.35; // 邻居连锁概率
const float INIT_NOISE  = 0.08;  // 初始负载噪声
const int   SPARK_NODE  = -1;    // -1=随机, 其他=指定

// ─── 节点 ───────────────────────────────────────────────────
struct Node {
    float load = 0.0f;   // 当前负载 0~1
    float cap  = 1.0f;   // 容量上限
    bool  alive = true;
    bool  spark = false;  // 是否为引爆节点
    sf::Vector2f pos;
    sf::CircleShape shape;
    
    Node(float l=0, float c=1) : load(l), cap(c) {
        shape.setRadius(6);
        shape.setFillColor(sf::Color(60, 180, 100));
        shape.setOutlineThickness(1.5);
        shape.setOutlineColor(sf::Color(80, 220, 120));
    }
    
    float health() const {
        if (!alive) return 0.0f;
        return max(0.f, 1.f - load / cap);
    }
    
    void updateColor() {
        if (!alive) {
            shape.setFillColor(sf::Color(30, 30, 35));
            shape.setOutlineColor(sf::Color(60, 60, 65));
            return;
        }
        float h = health();
        if (spark) {
            shape.setFillColor(sf::Color(255, 60, 60));
            shape.setOutlineColor(sf::Color(255, 120, 120));
        } else if (h > 0.6) {
            shape.setFillColor(sf::Color(60, 200, 100));
            shape.setOutlineColor(sf::Color(80, 230, 130));
        } else if (h > 0.3) {
            shape.setFillColor(sf::Color(230, 200, 50));
            shape.setOutlineColor(sf::Color(255, 220, 80));
        } else {
            shape.setFillColor(sf::Color(230, 80, 50));
            shape.setOutlineColor(sf::Color(255, 120, 80));
        }
    }
};

// ─── 状态 ───────────────────────────────────────────────────
enum class Phase { IDLE, CASCADE, DONE };
Phase phase = Phase::IDLE;
vector<Node> nodes;
vector<vector<int>> adj;
vector<pair<int,int>> edges_gfx;
int spark_node = -1;
int failed_count = 0;
int tick = 0;
random_device rd;
mt19937 rng;

// 统计
float avg_health_before = 0;
float cascade_peak = 0; // 最大扩散时刻

// ─── 布局：能量优先的力导向布局 ─────────────────────────────
void initLayout() {
    nodes.resize(N);
    adj.assign(N, {});
    
    // 用简化力导向布局初始化位置
    for (int i = 0; i < N; i++) {
        float angle = i * 2 * M_PI / N;
        float r = min(W, H) * 0.32f;
        nodes[i].pos = sf::Vector2f(
            W/2.f + r * cos(angle),
            H/2.f + r * sin(angle)
        );
    }
    
    // Barabási–Albert 无标度网络：优先连接高度数节点
    // 初始完全图 m=3
    for (int i = 0; i < min(4, N); i++) {
        for (int j = i+1; j < min(4, N); j++) {
            if (i != j) adj[i].push_back(j), adj[j].push_back(i);
        }
    }
    // 逐个添加其余节点
    vector<int> deg(N, 0);
    for (int i = 0; i < 4; i++) deg[i] = 3;
    for (int i = 4; i < N; i++) {
        int m = 2 + (i % 2); // 每步加2~3条边
        vector<float> probs(N, 0);
        float total = 0;
        for (int j = 0; j < i; j++) {
            probs[j] = deg[j] + 1; // 非线性优先
            total += probs[j];
        }
        for (int j = 0; j < i; j++) probs[j] /= total;
        
        int connected = 0;
        for (int k = 0; k < m && connected < m; k++) {
            float r = uniform_real_distribution<float>(0, 1)(rng);
            float acc = 0;
            for (int j = 0; j < i; j++) {
                acc += probs[j];
                if (r <= acc) {
                    bool exists = false;
                    for (int x : adj[i]) if (x == j) { exists = true; break; }
                    if (!exists && j != i) {
                        adj[i].push_back(j);
                        adj[j].push_back(i);
                        deg[i]++; deg[j]++;
                        connected++;
                    }
                    break;
                }
            }
        }
    }
    
    // 边列表（用于绘制）
    edges_gfx.clear();
    for (int i = 0; i < N; i++) {
        for (int j : adj[i]) {
            if (j > i) edges_gfx.emplace_back(i, j);
        }
    }
    
    // 节点容量：hub大，leaf小（无标度特性）
    for (int i = 0; i < N; i++) {
        int d = adj[i].size();
        nodes[i].cap = 0.4f + d * 0.15f + uniform_real_distribution<float>(0, 0.2f)(rng);
        nodes[i].load = nodes[i].cap * (0.4f + uniform_real_distribution<float>(0, INIT_NOISE)(rng));
        nodes[i].alive = true;
        nodes[i].spark = false;
        nodes[i].updateColor();
    }
}

// ─── 力导向布局松弛（每帧微调）──────────────────────────────
void relaxLayout() {
    const float REPULSE = 8000;
    const float ATTRACT  = 0.04;
    const float DAMPING = 0.85;
    static vector<sf::Vector2f> vel(N, {0,0});
    
    vector<sf::Vector2f> force(N, {0,0});
    
    for (int i = 0; i < N; i++) {
        for (int j = i+1; j < N; j++) {
            sf::Vector2f d = nodes[i].pos - nodes[j].pos;
            float dist = sqrt(d.x*d.x + d.y*d.y);
            if (dist < 1) dist = 1;
            float f = REPULSE / (dist * dist);
            force[i] += d / dist * f;
            force[j] -= d / dist * f;
        }
    }
    
    for (auto [a,b] : edges_gfx) {
        sf::Vector2f d = nodes[b].pos - nodes[a].pos;
        float dist = sqrt(d.x*d.x + d.y*d.y);
        if (dist > 1) {
            force[a] += d * ATTRACT;
            force[b] -= d * ATTRACT;
        }
    }
    
    for (int i = 0; i < N; i++) {
        if (!nodes[i].alive) continue;
        vel[i] = (vel[i] + force[i]) * DAMPING;
        float spd = sqrt(vel[i].x*vel[i].x + vel[i].y*vel[i].y);
        if (spd > 3) vel[i] *= 3/spd;
        nodes[i].pos += vel[i];
        // 边界
        nodes[i].pos.x = max(25.f, min(float(W-25), nodes[i].pos.x));
        nodes[i].pos.y = max(25.f, min(float(H-25), nodes[i].pos.y));
    }
    
    // 更新 shape 位置
    for (int i = 0; i < N; i++) {
        nodes[i].shape.setPosition(nodes[i].pos.x - 6, nodes[i].pos.y - 6);
    }
}

// ─── 引爆 ───────────────────────────────────────────────────
void triggerSpark(int idx) {
    spark_node = (idx >= 0 && idx < N) ? idx : uniform_int_distribution<int>(0, N-1)(rng);
    nodes[spark_node].load = nodes[spark_node].cap * 1.05f;
    nodes[spark_node].spark = true;
    nodes[spark_node].alive = false;
    failed_count = 1;
    cascade_peak = 0;
    phase = Phase::CASCADE;
    tick = 0;
    
    // 记录初始健康度
    float sum = 0;
    for (auto& n : nodes) sum += n.health();
    avg_health_before = sum / N;
}

// ─── 单步模拟 ───────────────────────────────────────────────
void stepSim() {
    if (phase != Phase::CASCADE) return;
    tick++;
    
    // 1. 负载重分配：死亡节点的分担给存活邻居
    vector<int> newly_dead;
    for (int i = 0; i < N; i++) {
        if (!nodes[i].alive && nodes[i].load > nodes[i].cap) {
            float excess = nodes[i].load - nodes[i].cap;
            int alive_neighbors = 0;
            for (int nb : adj[i]) if (nodes[nb].alive) alive_neighbors++;
            if (alive_neighbors > 0) {
                float share = excess / alive_neighbors;
                for (int nb : adj[i]) {
                    if (nodes[nb].alive) {
                        nodes[nb].load += share;
                    }
                }
            }
        }
        if (!nodes[i].alive && nodes[i].load > 0) {
            nodes[i].load *= 0.95f; // 缓慢衰减
        }
    }
    
    // 2. 过载检查
    for (int i = 0; i < N; i++) {
        if (!nodes[i].alive) continue;
        float h = nodes[i].health();
        if (h < 0) {
            nodes[i].alive = false;
            failed_count++;
            // 过载传播概率
            for (int nb : adj[i]) {
                if (nodes[nb].alive && uniform_real_distribution<float>(0,1)(rng) < CASCADE_PROB) {
                    nodes[nb].load += nodes[nb].cap * 0.3f; // 邻居分摊负载
                }
            }
        }
    }
    
    // 3. 自然恢复（部分低负载节点缓慢恢复）
    for (int i = 0; i < N; i++) {
        if (!nodes[i].alive) continue;
        if (nodes[i].load < nodes[i].cap * FAIL_THRESH) {
            nodes[i].load *= 0.995f;
        }
    }
    
    for (int i = 0; i < N; i++) nodes[i].updateColor();
    
    // 统计峰值
    if (failed_count > cascade_peak) cascade_peak = failed_count;
    
    // 稳定检查
    int alive = 0;
    for (auto& n : nodes) if (n.alive) alive++;
    if (alive == 0 || tick > 300) phase = Phase::DONE;
}

// ─── 绘制 ───────────────────────────────────────────────────
sf::Font font;

void drawNetwork(sf::RenderWindow& win) {
    sf::RectangleShape bg(sf::Vector2f(W, H));
    bg.setFillColor(sf::Color(12, 12, 18));
    win.draw(bg);
    
    // 边
    for (auto [a,b] : edges_gfx) {
        bool aa = nodes[a].alive, bb = nodes[b].alive;
        sf::Color col;
        if (!aa && !bb) col = sf::Color(30, 30, 35, 100);
        else if (!aa || !bb) col = sf::Color(60, 55, 50, 120);
        else {
            float ha = nodes[a].health(), hb = nodes[b].health();
            float h = (ha+hb)/2;
            int g = int(80 + h*100);
            col = sf::Color(50, g, 80, 180);
        }
        sf::Vertex line[] = {
            sf::Vertex(nodes[a].pos, col),
            sf::Vertex(nodes[b].pos, col)
        };
        win.draw(line, 2, sf::Lines);
    }
    
    // 节点
    for (int i = 0; i < N; i++) {
        // 发光效果（hub更亮）
        if (nodes[i].alive && nodes[i].health() > 0.4f) {
            sf::CircleShape glow(12);
            glow.setPosition(nodes[i].pos.x - 12, nodes[i].pos.y - 12);
            glow.setFillColor(sf::Color(0,0,0,0));
            glow.setOutlineColor(nodes[i].shape.getFillColor());
            glow.setOutlineThickness(0.5);
            glow.setOutlineColor(sf::Color(
                nodes[i].shape.getFillColor().r,
                nodes[i].shape.getFillColor().g,
                nodes[i].shape.getFillColor().b, 60));
            win.draw(glow);
        }
        win.draw(nodes[i].shape);
        
        // 标签（仅hub）
        if (adj[i].size() >= 4 && nodes[i].alive) {
            // 度数标签
        }
    }
}

void drawHUD(sf::RenderWindow& win) {
    int alive = 0;
    for (auto& n : nodes) if (n.alive) alive++;
    
    // 标题
    sf::Text title;
    title.setFont(font);
    title.setString(L"🦋 连锁故障模拟器 · Cascade Failure");
    title.setCharacterSize(22);
    title.setFillColor(sf::Color(200, 200, 220));
    title.setPosition(20, 15);
    win.draw(title);
    
    // 副标题
    sf::Text sub;
    sub.setFont(font);
    sub.setString(L"一只节点故障 → 整个网络崩溃 | 点击任意节点引爆");
    sub.setCharacterSize(13);
    sub.setFillColor(sf::Color(120, 120, 150));
    sub.setPosition(20, 42);
    win.draw(sub);
    
    // 统计面板
    sf::RectangleShape panel(sf::Vector2f(260, 180));
    panel.setPosition(W - 275, 15);
    panel.setFillColor(sf::Color(20, 20, 30, 220));
    panel.setOutlineColor(sf::Color(60, 60, 90));
    panel.setOutlineThickness(1);
    win.draw(panel);
    
    auto drawStat = [&](const string& label, const string& val, int y, sf::Color col) {
        sf::Text t;
        t.setFont(font);
        t.setString(label);
        t.setCharacterSize(13);
        t.setFillColor(sf::Color(140, 140, 170));
        t.setPosition(W - 265, y);
        win.draw(t);
        
        sf::Text v;
        v.setFont(font);
        v.setString(val);
        v.setCharacterSize(15);
        v.setFillColor(col);
        v.setPosition(W - 265, y + 18);
        win.draw(v);
    };
    
    drawStat("存活节点", to_string(alive) + " / " + to_string(N), 25, sf::Color(80, 200, 120));
    drawStat("故障节点", to_string(failed_count) + " (" + to_string(int(failed_count*100.f/N)) + "%)", 62, sf::Color(230, 80, 60));
    drawStat("阶段", phase == Phase::IDLE ? "待机" : phase == Phase::CASCADE ? "连锁中" : "稳定", 99, sf::Color(200, 180, 100));
    drawStat("模拟步", to_string(tick), 136, sf::Color(130, 130, 170));
    
    // 阶段提示
    sf::Text hint;
    hint.setFont(font);
    hint.setCharacterSize(12);
    if (phase == Phase::IDLE) {
        hint.setString(L"[ 点击节点引爆 ]  [ R ] 重置  [ Space ] 随机引爆");
        hint.setFillColor(sf::Color(100, 200, 150));
    } else if (phase == Phase::CASCADE) {
        hint.setString(L"⚡ 连锁扩散中... [ R ] 重置  [ Space ] 下一轮");
        hint.setFillColor(sf::Color(255, 180, 80));
    } else {
        string peak_pct = to_string(int(cascade_peak * 100.f / N));
        string msg = "峰值故障: " + peak_pct + "% | " + (cascade_peak > N*0.5 ? "⚠️ 灾难性崩溃" : cascade_peak > N*0.2 ? "⚡ 重大故障" : "✓ 受控");
        hint.setString(msg + "  [ R ] 重置  [ Space ] 再试");
        hint.setFillColor(cascade_peak > N*0.5 ? sf::Color(255,80,60) : sf::Color(100, 200, 130));
    }
    hint.setPosition(20, H - 30);
    win.draw(hint);
    
    // 图例
    sf::Text legend;
    legend.setFont(font);
    legend.setString(L"●健康  ●紧张  ●过载  ●已故");
    legend.setCharacterSize(11);
    legend.setFillColor(sf::Color(100, 100, 130));
    legend.setPosition(W/2 - 90, H - 30);
    win.draw(legend);
}

// ─── 主循环 ───────────────────────────────────────────────
int main() {
    rng = mt19937(rd());
    
    sf::RenderWindow win(sf::VideoMode(W, H), "🦋 连锁故障模拟器", sf::Style::Close);
    win.setFramerateLimit(60);
    
    // 加载字体（回退到内置）
    if (!font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        // 尝试其他路径
        const char* paths[] = {
            "/usr/share/fonts/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
            "/usr/share/fonts/TTF/DejaVuSans.ttf"
        };
        for (auto p : paths) {
            if (font.loadFromFile(p)) break;
        }
    }
    
    initLayout();
    // 计算初始平均健康度
    float sum = 0;
    for (auto& n : nodes) sum += n.health();
    avg_health_before = sum / N;
    
    while (win.isOpen()) {
        sf::Event e;
        while (win.pollEvent(e)) {
            if (e.type == sf::Event::Closed) win.close();
            if (e.type == sf::Event::KeyPressed) {
                if (e.key.code == sf::Keyboard::R) {
                    phase = Phase::IDLE;
                    spark_node = -1;
                    failed_count = 0;
                    tick = 0;
                    cascade_peak = 0;
                    initLayout();
                    float s2 = 0;
                    for (auto& n : nodes) s2 += n.health();
                    avg_health_before = s2 / N;
                }
                if (e.key.code == sf::Keyboard::Space) {
                    if (phase == Phase::IDLE || phase == Phase::DONE) {
                        triggerSpark(-1);
                    }
                }
            }
            if (e.type == sf::Event::MouseButtonPressed && phase == Phase::IDLE) {
                float mx = e.mouseButton.x, my = e.mouseButton.y;
                for (int i = 0; i < N; i++) {
                    sf::Vector2f d = nodes[i].pos - sf::Vector2f(mx, my);
                    if (sqrt(d.x*d.x + d.y*d.y) < 15) {
                        triggerSpark(i);
                        break;
                    }
                }
            }
        }
        
        relaxLayout();
        stepSim();
        
        win.clear();
        drawNetwork(win);
        drawHUD(win);
        win.display();
    }
    
    return 0;
}
