/**
 * Chaos Game - 从混沌中涌现秩序
 * 
 * 混沌理论的核心演示：
 * - 纯随机迭代 → 确定性分形结构
 * - 蝴蝶效应：微小的概率规则造就宏大的图案
 * 
 * 运行: g++ -O2 chaos_game.cpp -o chaos && ./chaos
 */
#include <iostream>
#include <vector>
#include <random>
#include <cmath>

struct Point { double x, y; };

// Sierpinski 三角形顶点
const Point VERTICES[] = {
    {0.0, 1.0},        // 顶点 A (上)
    {-0.866, -0.5},    // 顶点 B (左下)
    {0.866, -0.5}      // 顶点 C (右下)
};

int main() {
    const int WIDTH = 80, HEIGHT = 40;
    const int ITERATIONS = 100000;
    
    std::vector<std::vector<char>> canvas(HEIGHT, std::vector<char>(WIDTH, ' '));
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> vertex_dist(0, 2);
    
    Point p = {0.0, 0.0};  // 初始点
    
    // 混沌游戏核心：随机选择顶点，跳到中点
    for (int i = 0; i < ITERATIONS; ++i) {
        int v = vertex_dist(gen);
        p.x = (p.x + VERTICES[v].x) / 2;
        p.y = (p.y + VERTICES[v].y) / 2;
        
        // 映射到画布
        int col = static_cast<int>((p.x + 1) * WIDTH / 2);
        int row = static_cast<int>((1 - p.y) * HEIGHT / 2);
        
        if (row >= 0 && row < HEIGHT && col >= 0 && col < WIDTH) {
            canvas[row][col] = '*';
        }
    }
    
    // 输出分形
    std::cout << "\n  Sierpinski Triangle - 混沌游戏\n";
    std::cout << "  " << std::string(WIDTH, '=') << "\n\n";
    
    for (const auto& row : canvas) {
        std::cout << "  ";
        for (char c : row) std::cout << c;
        std::cout << '\n';
    }
    
    std::cout << "\n  混沌中涌现秩序 · 蝴蝶扇翅千里之外\n\n";
    return 0;
}
