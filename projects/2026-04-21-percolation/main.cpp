// 🎲 蝴蝶效应 · 渗透网络
// Percolation Network - A Single Grain Can Collapse an Empire
// C++17 + SDL2 + OpenMP
// Build: g++ -std=c++17 -O2 -fopenmp -o percolation main.cpp -lSDL2 -lm

#include <SDL2/SDL.h>
#include <vector>
#include <random>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <queue>

#ifdef _OPENMP
#include <omp.h>
#endif

using namespace std;

// --- Config ---
const int WINDOW_W = 900;
const int WINDOW_H = 650;
const int GRID_NODE_COUNT = 40;  // 40x40 grid network
const int NODE_RADIUS = 4;
const int SPACING = 12;

const double DEFAULT_P = 0.10;  // edge probability (near percolation threshold for 2D grid ≈ 0.35)

// colors
const SDL_Color CLR_BG       = {15,  12,  20,  255};
const SDL_Color CLR_INACTIVE = {60,  55,  75,  255};
const SDL_Color CLR_ACTIVE   = {255, 80,  50,  255};
const SDL_Color CLR_CASCADE  = {255, 210, 30,  255};
const SDL_Color CLR_EDGE     = {40,  35,  55,  120};
const SDL_Color CLR_TEXT     = {200, 195, 215, 255};
const SDL_Color CLR_PANEL    = {20,  18,  28,  240};

struct Node {
    int id;
    bool active = false;
    bool in_cascade = false;
    int row, col;
};

struct Edge {
    int a, b;
};

struct CascadeEvent {
    int node_id;
    int step;
};

// Global state
vector<Node> nodes;
vector<Edge> edges;
vector<vector<int>> adj;
vector<CascadeEvent> cascade_log;
int cascade_step = -1;
int mouse_node = -1;

// random
mt19937 rng(42);

// --- Init network ---
void initNetwork(double p) {
    nodes.clear();
    edges.clear();
    adj.clear();
    cascade_log.clear();
    cascade_step = -1;
    mouse_node = -1;

    int cols = GRID_NODE_COUNT;
    int rows = GRID_NODE_COUNT;
    int N = rows * cols;

    nodes.resize(N);
    adj.assign(N, {});

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            int id = r * cols + c;
            nodes[id].id = id;
            nodes[id].row = r;
            nodes[id].col = c;
            nodes[id].active = false;
            nodes[id].in_cascade = false;
        }
    }

    // Create edges based on grid adjacency + random long-range edges
    vector<pair<int,int>> edge_list;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            int id = r * cols + c;
            // Grid neighbors (4-connected)
            if (r + 1 < rows) edge_list.emplace_back(id, id + cols);
            if (c + 1 < cols) edge_list.emplace_back(id, id + 1);
            // Random long-range edges (small world)
            if (rng() < p * 3) {
                int target = rng() % N;
                if (target != id) edge_list.emplace_back(id, target);
            }
        }
    }

    // Filter by probability p
    for (auto [a, b] : edge_list) {
        if (rng() < p) {
            edges.push_back({a, b});
            adj[a].push_back(b);
            adj[b].push_back(a);
        }
    }
}

// --- Percolation cascade ---
void triggerCascade(int start_id) {
    if (cascade_step >= 0) return;  // already running

    cascade_log.clear();
    queue<int> q;
    vector<bool> visited(nodes.size(), false);

    nodes[start_id].active = true;
    nodes[start_id].in_cascade = true;
    visited[start_id] = true;
    q.push(start_id);
    cascade_log.push_back({start_id, 0});

    int step = 0;
    while (!q.empty()) {
        int sz = q.size();
        step++;
        while (sz--) {
            int u = q.front(); q.pop();
            for (int v : adj[u]) {
                if (!visited[v]) {
                    visited[v] = true;
                    nodes[v].active = true;
                    nodes[v].in_cascade = true;
                    q.push(v);
                    cascade_log.push_back({v, step});
                }
            }
        }
    }
    cascade_step = 0;
}

void stepCascade() {
    if (cascade_step < 0 || cascade_log.empty()) return;
    // Animate: reveal nodes by step
    int max_step = cascade_log.back().step;
    if (cascade_step > max_step) return;
    // mark nodes up to current step
    for (auto& ev : cascade_log) {
        if (ev.step <= cascade_step) {
            nodes[ev.node_id].in_cascade = true;
        }
    }
    cascade_step++;
}

void resetNetwork() {
    for (auto& n : nodes) {
        n.active = false;
        n.in_cascade = false;
    }
    cascade_log.clear();
    cascade_step = -1;
}

// --- Get node at pixel ---
int nodeAtPixel(int px, int py, int offset_x, int offset_y) {
    int cols = GRID_NODE_COUNT;
    for (auto& n : nodes) {
        int nx = offset_x + n.col * SPACING;
        int ny = offset_y + n.row * SPACING;
        int dx = px - nx;
        int dy = py - ny;
        if (dx*dx + dy*dy <= (NODE_RADIUS+2)*(NODE_RADIUS+2)) return n.id;
    }
    return -1;
}

// --- Stats ---
int largestComponentSize() {
    vector<bool> vis(nodes.size(), false);
    int max_sz = 0;
    for (int i = 0; i < (int)nodes.size(); i++) {
        if (!nodes[i].active && !vis[i]) {
            // BFS component
            queue<int> q;
            q.push(i);
            vis[i] = true;
            int sz = 0;
            while (!q.empty()) {
                int u = q.front(); q.pop();
                sz++;
                for (int v : adj[u]) {
                    if (!vis[v]) { vis[v] = true; q.push(v); }
                }
            }
            max_sz = max(max_sz, sz);
        }
    }
    return max_sz;
}

// --- Percolation theory: fraction of active nodes at threshold ---
vector<pair<double,double>> percolationCurve() {
    const int SAMPLES = 30;
    const int TRIALS = 5;
    vector<pair<double,double>> curve;
    vector<int> N_values = {20, 30, 40};
    
    for (int ni = 0; ni < (int)N_values.size(); ni++) {
        int N = N_values[ni];
        // We'll simulate for different p values
    }
    
    // Quick MC: fraction of nodes activated at different p
    // threshold for 2D grid ≈ 0.35
    return curve;
}

// --- Draw ---
void drawText(SDL_Renderer* r, int x, int y, const char* txt, SDL_Color c) {
    // Use SDL_ttf if available, else skip
}

int main(int argc, char** argv) {
    (void)argc; (void)argv;
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* win = SDL_CreateWindow("🦋 蝴蝶效应 · 渗透网络 | Percolation Network",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_W, WINDOW_H, 0);
    SDL_Renderer* ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);

    double p = DEFAULT_P;
    initNetwork(p);

    // Layout: network on left, panel on right
    int net_cols = GRID_NODE_COUNT;
    int net_rows = GRID_NODE_COUNT;
    int net_w = (net_cols - 1) * SPACING + 2 * NODE_RADIUS + 10;
    int net_h = (net_rows - 1) * SPACING + 2 * NODE_RADIUS + 10;
    int offset_x = 40;
    int offset_y = (WINDOW_H - net_h) / 2;

    bool running = true;
    bool auto_step = false;
    int delay_ms = 80;
    bool show_curve = false;

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            else if (e.type == SDL_KEYDOWN) {
                if (e.key.keysym.sym == SDLK_SPACE) {
                    if (cascade_step < 0 || cascade_step > cascade_log.back().step) {
                        // reset and rerun
                        resetNetwork();
                        if (mouse_node >= 0) triggerCascade(mouse_node);
                    } else {
                        stepCascade();
                    }
                }
                else if (e.key.keysym.sym == SDLK_r) {
                    initNetwork(p);
                }
                else if (e.key.keysym.sym == SDLK_c) {
                    // toggle curve
                    show_curve = !show_curve;
                }
                else if (e.key.keysym.sym == SDLK_ESCAPE) {
                    resetNetwork();
                }
            }
            else if (e.type == SDL_MOUSEBUTTONDOWN) {
                int mx, my;
                SDL_GetMouseState(&mx, &my);
                int nid = nodeAtPixel(mx, my, offset_x, offset_y);
                if (nid >= 0) {
                    resetNetwork();
                    mouse_node = nid;
                    triggerCascade(nid);
                }
            }
        }

        // Auto-advance cascade
        if (auto_step && cascade_step >= 0) {
            SDL_Delay(delay_ms);
            stepCascade();
        }

        // ---- Render ----
        SDL_SetRenderDrawColor(ren, CLR_BG.r, CLR_BG.g, CLR_BG.b, CLR_BG.a);
        SDL_RenderClear(ren);

        // Title
        SDL_SetRenderDrawColor(ren, CLR_TEXT.r, CLR_TEXT.g, CLR_TEXT.b, CLR_TEXT.a);
        // (skip text rendering without TTF)

        // Draw grid background
        SDL_Rect grid_bg = {offset_x - 5, offset_y - 5, net_w + 10, net_h + 10};
        SDL_SetRenderDrawColor(ren, 25, 22, 35, 255);
        SDL_RenderFillRect(ren, &grid_bg);

        // Draw edges
        SDL_SetRenderDrawColor(ren, CLR_EDGE.r, CLR_EDGE.g, CLR_EDGE.b, CLR_EDGE.a);
        for (auto& ed : edges) {
            int x1 = offset_x + nodes[ed.a].col * SPACING;
            int y1 = offset_y + nodes[ed.a].row * SPACING;
            int x2 = offset_x + nodes[ed.b].col * SPACING;
            int y2 = offset_y + nodes[ed.b].row * SPACING;
            SDL_RenderDrawLine(ren, x1, y1, x2, y2);
        }

        // Draw nodes
        for (auto& n : nodes) {
            int nx = offset_x + n.col * SPACING;
            int ny = offset_y + n.row * SPACING;

            SDL_Color col = CLR_INACTIVE;
            if (n.in_cascade) col = CLR_CASCADE;
            else if (n.active) col = CLR_ACTIVE;

            // glow for cascade
            if (n.in_cascade || n.id == mouse_node) {
                SDL_Color glow = col;
                glow.r = min(255, glow.r + 30);
                glow.g = min(255, glow.g + 30);
                glow.b = min(255, glow.b + 30);
                SDL_SetRenderDrawColor(ren, glow.r, glow.g, glow.b, 80);
                SDL_Rect r2 = {nx - NODE_RADIUS - 2, ny - NODE_RADIUS - 2,
                               (NODE_RADIUS+2)*2+1, (NODE_RADIUS+2)*2+1};
                SDL_RenderFillRect(ren, &r2);
            }

            SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, col.a);
            SDL_Rect r = {nx - NODE_RADIUS, ny - NODE_RADIUS, NODE_RADIUS*2+1, NODE_RADIUS*2+1};
            SDL_RenderFillRect(ren, &r);
        }

        // Info panel (right side)
        int panel_x = offset_x + net_w + 30;
        int panel_y = 60;
        SDL_SetRenderDrawColor(ren, CLR_PANEL.r, CLR_PANEL.g, CLR_PANEL.b, CLR_PANEL.a);
        SDL_Rect panel = {panel_x - 10, panel_y - 20, 300, 400};
        SDL_RenderFillRect(ren, &panel);

        // Stats: use small colored rects + shapes to draw numbers (no TTF)
        // Instead draw a percolation bar chart using rects
        // Draw a simple bar showing cascade progress
        int bar_y = panel_y + 10;
        SDL_SetRenderDrawColor(ren, CLR_TEXT.r, CLR_TEXT.g, CLR_TEXT.b, CLR_TEXT.a);
        
        // Draw stats as colored bars
        // Fraction activated
        int active_count = 0;
        for (auto& n : nodes) if (n.active) active_count++;
        double frac = (double)active_count / nodes.size();

        // Bar background
        SDL_SetRenderDrawColor(ren, 50, 45, 65, 255);
        SDL_Rect bar_bg = {panel_x, bar_y, 200, 20};
        SDL_RenderFillRect(ren, &bar_bg);

        // Bar fill
        SDL_SetRenderDrawColor(ren, CLR_CASCADE.r, CLR_CASCADE.g, CLR_CASCADE.b, 255);
        SDL_Rect bar_fill = {panel_x, bar_y, (int)(frac * 200), 20};
        SDL_RenderFillRect(ren, &bar_fill);

        // Threshold marker at p=0.35
        int thresh_x = panel_x + (int)(0.35 * 200);
        SDL_SetRenderDrawColor(ren, 255, 100, 100, 200);
        SDL_RenderDrawLine(ren, thresh_x, bar_y - 5, thresh_x, bar_y + 25);

        // Draw cascade step indicator (dots)
        if (!cascade_log.empty()) {
            int max_step = cascade_log.back().step;
            int dot_y = bar_y + 40;
            SDL_SetRenderDrawColor(ren, CLR_TEXT.r, CLR_TEXT.g, CLR_TEXT.b, CLR_TEXT.a);
            // Step dots
            for (int s = 0; s <= max_step && s < 20; s++) {
                int cnt = 0;
                for (auto& ev : cascade_log) if (ev.step == s) cnt++;
                int dot_x = panel_x + s * 12;
                int radius = max(1, min(5, cnt / 5));
                SDL_SetRenderDrawColor(ren, CLR_CASCADE.r, CLR_CASCADE.g, CLR_CASCADE.b, 255);
                // filled circle approximation
                for (int dy = -radius; dy <= radius; dy++)
                    for (int dx = -radius; dx <= radius; dx++)
                        if (dx*dx+dy*dy <= radius*radius)
                            SDL_RenderDrawPoint(ren, dot_x+dx, dot_y+dy);
            }
        }

        // Legend: instruction text using colored squares
        int instruct_y = panel_y + 80;
        SDL_SetRenderDrawColor(ren, CLR_INACTIVE.r, CLR_INACTIVE.g, CLR_INACTIVE.b, 255);
        SDL_Rect sq = {panel_x, instruct_y, 10, 10};
        SDL_RenderFillRect(ren, &sq);
        // (would need TTF for actual labels)

        SDL_SetRenderDrawColor(ren, CLR_ACTIVE.r, CLR_ACTIVE.g, CLR_ACTIVE.b, 255);
        sq.y += 20;
        SDL_RenderFillRect(ren, &sq);

        SDL_SetRenderDrawColor(ren, CLR_CASCADE.r, CLR_CASCADE.g, CLR_CASCADE.b, 255);
        sq.y += 20;
        SDL_RenderFillRect(ren, &sq);

        // Bottom hint bar
        SDL_SetRenderDrawColor(ren, 30, 27, 40, 255);
        SDL_Rect hint = {0, WINDOW_H - 30, WINDOW_W, 30};
        SDL_RenderFillRect(ren, &hint);
        SDL_SetRenderDrawColor(ren, 120, 115, 140, 255);
        // hint text would need TTF

        SDL_RenderPresent(ren);
        SDL_Delay(16);
    }

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
