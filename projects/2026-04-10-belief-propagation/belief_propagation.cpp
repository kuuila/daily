/**
 * 🦋 信念传播网络 (Belief Propagation Network)
 * 
 * 模拟单条初始信息如何在社交网络中传播并变形
 * 基于贝叶斯推理、同化偏差、级联放大和回声室效应
 * 
 * 编译: g++ -std=c++17 -o belief_propagation belief_propagation.cpp -lSDL2 -lm
 */

#include <SDL2/SDL.h>
#include <vector>
#include <cmath>
#include <random>
#include <algorithm>
#include <cstdlib>

using namespace std;

// ============ 配置 ============
const int SCREEN_W = 1200;
const int SCREEN_H = 800;
const int NODE_COUNT = 80;
const float RECEPTIVITY = 0.08f;      // 信念更新强度
const float ASSIMILATION_BIAS = 0.3f;  // 同化偏差系数
const int RANDOM_EDGE_PROB = 15;       // 随机边概率(%)
const float CASCADE_THRESHOLD = 0.4f;  // 级联放大阈值

// ============ 工具函数 ============
float sigmoid(float x) {
    return 1.0f / (1.0f + exp(-x));
}

float wrap(float v, float lo, float hi) {
    return lo + fmod(fmod(v - lo, hi - lo) + (hi - lo), hi - lo);
}

// ============ 节点 ============
struct Node {
    float x, y;        // 位置
    float belief;     // 信念值 [-1, 1], 负=不信, 正=相信
    float velocity_x, velocity_y;
    vector<int> neighbors;
    
    Node(float x_, float y_) : x(x_), y(y_), belief(0.0f), velocity_x(0.0f), velocity_y(0.0f) {}
};

float getHue(float belief) {
    // belief: -1(红) -> 0(灰) -> 1(绿)
    if (belief < 0) {
        return 0.0f + (belief + 1.0f) * 20.0f;  // 红色系
    } else {
        return 120.0f - belief * 40.0f;  // 绿色系
    }
}

SDL_Color beliefColor(float belief, float strength) {
    float hue = getHue(belief);
    float sat = 0.7f + 0.3f * strength;
    float lig = 0.3f + 0.4f * strength;
    
    // HSL -> RGB
    float c = (1.0f - fabs(2.0f * lig - 1.0f)) * sat;
    float x = c * (1.0f - fabs(fmod(hue / 60.0f, 2.0f) - 1.0f));
    float m = lig - c / 2.0f;
    
    float r, g, b;
    if (hue < 60) { r = c; g = x; b = 0; }
    else if (hue < 120) { r = x; g = c; b = 0; }
    else if (hue < 180) { r = 0; g = c; b = x; }
    else if (hue < 240) { r = 0; g = x; b = c; }
    else if (hue < 300) { r = x; g = 0; b = c; }
    else { r = c; g = 0; b = x; }
    
    return SDL_Color{(Uint8)((r + m) * 255), (Uint8)((g + m) * 255), (Uint8)((b + m) * 255), 255};
}

// ============ 小世界网络 (Watts-Strogatz) ============
vector<vector<int>> wattsStrogatz(int n, int k, float beta, mt19937 &rng) {
    vector<vector<int>> adj(n);
    
    // 环形网格
    for (int i = 0; i < n; i++) {
        for (int j = 1; j <= k / 2; j++) {
            int ni = (i + j) % n;
            adj[i].push_back(ni);
            adj[ni].push_back(i);
        }
    }
    
    // 随机重连
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < adj[i].size(); j++) {
            int ni = adj[i][j];
            if (ni <= i) continue;  // 每条边只处理一次
            
            if (uniform_real_distribution<float>(0, 1)(rng) < beta) {
                // 移除边
                auto &v1 = adj[i];
                v1.erase(remove(v1.begin(), v1.end(), ni), v1.end());
                auto &v2 = adj[ni];
                v2.erase(remove(v2.begin(), v2.end(), i), v2.end());
                
                // 随机重连
                int new_ni;
                int attempts = 0;
                do {
                    new_ni = uniform_int_distribution<int>(0, n - 1)(rng);
                    attempts++;
                } while ((new_ni == i || find(adj[i].begin(), adj[i].end(), new_ni) != adj[i].end()) && attempts < 100);
                
                if (attempts < 100) {
                    adj[i].push_back(new_ni);
                    adj[new_ni].push_back(i);
                }
            }
        }
    }
    
    return adj;
}

// ============ 主程序 ============
int main(int argc, char *argv[]) {
    (void)argc; (void)argv;
    
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "SDL init failed: %s\n", SDL_GetError());
        return 1;
    }
    
    SDL_Window *win = SDL_CreateWindow(
        "Belief Propagation Network - 蝴蝶效应模拟",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_W, SCREEN_H, SDL_WINDOW_SHOWN
    );
    if (!win) {
        fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) {
        fprintf(stderr, "Renderer creation failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    
    // 初始化网络
    mt19937 rng(42);
    vector<Node> nodes;
    nodes.reserve(NODE_COUNT);
    
    // 节点位置（圆形分布）
    for (int i = 0; i < NODE_COUNT; i++) {
        float angle = 2.0f * M_PI * i / NODE_COUNT;
        float r = 300.0f;
        float x = SCREEN_W / 2.0f + r * cos(angle) + uniform_real_distribution<float>(-50, 50)(rng);
        float y = SCREEN_H / 2.0f + r * sin(angle) + uniform_real_distribution<float>(-50, 50)(rng);
        nodes.emplace_back(x, y);
    }
    
    // 构建小世界网络
    auto adj = wattsStrogatz(NODE_COUNT, 6, 0.15f, rng);
    for (int i = 0; i < NODE_COUNT; i++) {
        nodes[i].neighbors = adj[i];
    }
    
    // 蝴蝶注入点（巴西）- 节点0
    nodes[0].belief = 1.0f;
    
    // 注入噪声到部分节点
    for (int i = 1; i < NODE_COUNT; i++) {
        if (uniform_real_distribution<float>(0, 1)(rng) < 0.3f) {
            nodes[i].belief = uniform_real_distribution<float>(-0.2f, 0.2f)(rng);
        }
    }
    
    bool running = true;
    bool paused = false;
    int frame = 0;
    int injectFrame = -1;  // 记录注入帧
    
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN) {
                if (e.key.keysym.sym == SDLK_SPACE) paused = !paused;
                if (e.key.keysym.sym == SDLK_r) {
                    // 重置
                    for (auto &n : nodes) n.belief = 0;
                    nodes[0].belief = 1.0f;
                    frame = 0;
                    injectFrame = -1;
                }
                if (e.key.keysym.sym == SDLK_ESCAPE) running = false;
            }
        }
        
        if (!paused) {
            frame++;
            
            // 每隔300帧再次注入（模拟新的蝴蝶）
            if (frame > 0 && frame % 300 == 0) {
                int target = uniform_int_distribution<int>(1, NODE_COUNT - 1)(rng);
                nodes[target].belief = uniform_real_distribution<float>(0.8f, 1.0f)(rng);
                if (injectFrame < 0) injectFrame = frame;
            }
            
            // ========== 信念传播模拟 ==========
            vector<float> newBeliefs(NODE_COUNT);
            
            for (int i = 0; i < NODE_COUNT; i++) {
                float belief = nodes[i].belief;
                float neighborInfluence = 0;
                int activeNeighbors = 0;
                
                // 计算邻居影响
                for (int nj : nodes[i].neighbors) {
                    float nb = nodes[nj].belief;
                    
                    // 同化偏差：偏好接近自己信念的信息
                    float similarity = 1.0f - fabs(belief - nb) / 2.0f;
                    float weight = 1.0f + ASSIMILATION_BIAS * similarity;
                    
                    // 级联放大：多数意见被放大
                    float sign = (nb > 0) ? 1.0f : -1.0f;
                    float magnitude = fabs(nb);
                    
                    if (magnitude > CASCADE_THRESHOLD) {
                        neighborInfluence += sign * magnitude * magnitude * weight;
                    } else {
                        neighborInfluence += sign * magnitude * weight * 0.5f;
                    }
                    activeNeighbors++;
                }
                
                if (activeNeighbors > 0) {
                    neighborInfluence /= activeNeighbors;
                    
                    // 贝叶斯更新：信念 = 先验 × 似然
                    float likelihood = tanh(neighborInfluence * 3.0f);
                    newBeliefs[i] = belief + RECEPTIVITY * likelihood * (1.0f - belief * belief);
                    
                    // 回声室效应：极端信念更难改变
                    if (fabs(belief) > 0.8f) {
                        newBeliefs[i] = belief + (newBeliefs[i] - belief) * 0.3f;
                    }
                } else {
                    newBeliefs[i] = belief;
                }
                
                // 限制范围
                newBeliefs[i] = max(-1.0f, min(1.0f, newBeliefs[i]));
            }
            
            // 应用更新
            for (int i = 0; i < NODE_COUNT; i++) {
                nodes[i].belief = newBeliefs[i];
            }
            
            // 节点轻微移动（保持稳定布局）
            for (auto &n : nodes) {
                n.velocity_x += uniform_real_distribution<float>(-0.1f, 0.1f)(rng);
                n.velocity_y += uniform_real_distribution<float>(-0.1f, 0.1f)(rng);
                n.velocity_x *= 0.95f;
                n.velocity_y *= 0.95f;
                n.x += n.velocity_x;
                n.y += n.velocity_y;
                
                // 边界
                n.x = max(30.0f, min(SCREEN_W - 30.0f, n.x));
                n.y = max(30.0f, min(SCREEN_H - 30.0f, n.y));
            }
        }
        
        // ========== 渲染 ==========
        SDL_SetRenderDrawColor(ren, 15, 15, 25, 255);
        SDL_RenderClear(ren);
        
        // 绘制边
        for (int i = 0; i < NODE_COUNT; i++) {
            for (int nj : nodes[i].neighbors) {
                if (nj <= i) continue;
                
                float belief = (nodes[i].belief + nodes[nj].belief) / 2.0f;
                SDL_Color col = beliefColor(belief, 0.3f);
                SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, 80);
                
                SDL_RenderDrawLine(ren, (int)nodes[i].x, (int)nodes[i].y,
                                         (int)nodes[nj].x, (int)nodes[nj].y);
            }
        }
        
        // 绘制节点
        for (int i = 0; i < NODE_COUNT; i++) {
            float strength = fabs(nodes[i].belief);
            float radius = 8.0f + strength * 8.0f;
            SDL_Color col = beliefColor(nodes[i].belief, strength);
            SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, 255);
            
            // 发光效果
            if (strength > 0.5f) {
                SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, 50);
                for (int k = 3; k > 0; k--) {
                    int r = (int)(radius + k * 4);
                    for (int dy = -r; dy <= r; dy++) {
                        for (int dx = -r; dx <= r; dx++) {
                            if (dx*dx + dy*dy <= r*r) {
                                SDL_RenderDrawPoint(ren, (int)nodes[i].x + dx, (int)nodes[i].y + dy);
                            }
                        }
                    }
                }
            }
            
            // 核心
            for (int dy = -(int)radius; dy <= (int)radius; dy++) {
                for (int dx = -(int)radius; dx <= (int)radius; dx++) {
                    if (dx*dx + dy*dy <= radius*radius) {
                        SDL_RenderDrawPoint(ren, (int)nodes[i].x + dx, (int)nodes[i].y + dy);
                    }
                }
            }
            
            // 标记蝴蝶注入点
            if (i == 0) {
                SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
                SDL_RenderDrawLine(ren, (int)nodes[0].x - 15, (int)nodes[0].y - 15,
                                         (int)nodes[0].x - 5, (int)nodes[0].y - 5);
                SDL_RenderDrawLine(ren, (int)nodes[0].x - 15, (int)nodes[0].y - 5,
                                         (int)nodes[0].x - 5, (int)nodes[0].y - 15);
            }
        }
        
        // UI文字
        SDL_Color white = {220, 220, 220, 255};
        SDL_Color green = {100, 255, 100, 255};
        SDL_Color red = {255, 100, 100, 255};
        
        auto drawText = [&](int x, int y, const char *txt, SDL_Color col) {
            (void)x; (void)y; (void)txt; (void)col;
        };
        
        // 统计信息
        float avgBelief = 0;
        float consensus = 0;
        for (auto &n : nodes) avgBelief += n.belief;
        avgBelief /= NODE_COUNT;
        
        float variance = 0;
        for (auto &n : nodes) variance += (n.belief - avgBelief) * (n.belief - avgBelief);
        variance /= NODE_COUNT;
        consensus = 1.0f - sqrt(variance);
        
        char buf[256];
        snprintf(buf, sizeof(buf), "Frame: %d | Avg Belief: %.2f | Consensus: %.1f%%", 
                 frame, avgBelief, consensus * 100);
        
        // 简化：直接用SDL渲染像素绘制示意
        SDL_SetRenderDrawColor(ren, 180, 180, 180, 200);
        SDL_Rect infoBar = {10, 10, 500, 60};
        SDL_RenderFillRect(ren, &infoBar);
        
        // 绘制颜色条示例
        SDL_SetRenderDrawColor(ren, 255, 80, 80, 255);  // 红色一端
        SDL_Rect legendR = {20, 50, 20, 10};
        SDL_RenderFillRect(ren, &legendR);
        
        SDL_SetRenderDrawColor(ren, 100, 100, 100, 255);  // 中性灰
        SDL_Rect legendN = {170, 50, 20, 10};
        SDL_RenderFillRect(ren, &legendN);
        
        SDL_SetRenderDrawColor(ren, 80, 255, 80, 255);  // 绿色一端
        SDL_Rect legendG = {320, 50, 20, 10};
        SDL_RenderFillRect(ren, &legendG);
        
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
        SDL_RenderPresent(ren);
    }
    
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
