/**
 * Belousov-Zhabotinsky (BZ) Reaction Simulator
 * 化学振荡器 · 混沌与秩序 · 蝴蝶效应的化学版
 * 
 * 蝴蝶效应: 一处化学浓度扰动如何扩散并改变全局振荡模式
 * 
 * 编译: g++ -O3 -std=c++17 -o bz bz_reaction.cpp -lpng
 * 运行: ./bz [width] [height] [frames]
 */

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <png.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Brusselator 模型参数 (BZ反应核心)
const double ALPHA = 1.2;       // 布鲁塞尔器alpha
const double BETA = 1.0;        // 布鲁塞尔器beta  
const double DT = 0.01;         // 时间步长

struct Grid {
    int width, height;
    double* u;   // 铈离子 [Ce4+]/[Ce3+] 比例
    double* v;   // 溴酸根浓度
    double* w;   // 中间产物浓度
    
    Grid(int W, int H) : width(W), height(H) {
        u = new double[width * height]();
        v = new double[width * height]();
        w = new double[width * height]();
        init();
    }
    
    ~Grid() {
        delete[] u; delete[] v; delete[] w;
    }
    
    inline int idx(int x, int y) const {
        x = (x + width) % width; 
        y = (y + height) % height;
        return y * width + x;
    }
    
    void init() {
        for (int i = 0; i < width * height; i++) {
            double r = (double)rand() / RAND_MAX;
            double theta = 2 * M_PI * r;
            u[i] = 0.5 + 0.1 * sin(theta);  // 初始扰动
            v[i] = 0.7 + 0.1 * cos(theta);
            w[i] = 0.8 + 0.05 * sin(2 * theta);
        }
    }
};

// Brusselator 模型微分方程
// du/dt = α - (β + 1)u + u²v
// dv/dt = βu - u²v
inline void brusselator(double& u, double& v, double dt) {
    double dudt = ALPHA - (BETA + 1.0)*u + u*u*v;
    double dvdt = BETA*u - u*u*v;
    u += dt * dudt;
    v += dt * dvdt;
}

void laplacian_diffusion(const Grid& g, double D, double* out, const double* in) {
    for (int y = 0; y < g.height; y++) {
        for (int x = 0; x < g.width; x++) {
            double center = in[g.idx(x, y)];
            double left   = in[g.idx(x-1, y)];
            double right  = in[g.idx(x+1, y)];
            double up     = in[g.idx(x, y-1)];
            double down   = in[g.idx(x, y+1)];
            out[g.idx(x, y)] = center + D * (left + right + up + down - 4.0*center);
        }
    }
}

void simulateBZ(Grid& g, int steps) {
    double* u_tmp = new double[g.width * g.height];
    double* v_tmp = new double[g.width * g.height];
    
    for (int t = 0; t < steps; t++) {
        // 蝴蝶翅膀: 施加一个微小扰动 (第100步)
        if (t == 100) {
            int cx = g.width / 2;
            int cy = g.height / 2;
            g.u[g.idx(cx, cy)] += 0.5;  // 蝴蝶扇动翅膀!
        }
        
        // 扩散
        laplacian_diffusion(g, 0.1, u_tmp, g.u);
        laplacian_diffusion(g, 0.05, v_tmp, g.v);
        
        // 反应
        for (int i = 0; i < g.width * g.height; i++) {
            double u = u_tmp[i], v = v_tmp[i];
            brusselator(u, v, DT * 5);
            u_tmp[i] = u; 
            v_tmp[i] = v;
        }
        
        // 写回
        memcpy(g.u, u_tmp, sizeof(double) * g.width * g.height);
        memcpy(g.v, v_tmp, sizeof(double) * g.width * g.height);
    }
    
    delete[] u_tmp; 
    delete[] v_tmp;
}

void writePNG(const char* filename, const Grid& g) {
    png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    png_infop info = png_create_info_struct(png);
    
    FILE* fp = fopen(filename, "wb");
    if (!fp) return;
    
    png_init_io(png, fp);
    
    png_set_IHDR(png, info, g.width, g.height, 8, PNG_COLOR_TYPE_RGB,
                 PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT,
                 PNG_FILTER_TYPE_DEFAULT);
    
    png_bytep* row_ptrs = new png_bytep[g.height];
    png_byte* img = new png_byte[g.width * g.height * 3];
    
    for (int y = 0; y < g.height; y++) {
        row_ptrs[y] = &img[y * g.width * 3];
        for (int x = 0; x < g.width; x++) {
            int i = g.idx(x, y);
            double u = g.u[i];
            double v = g.v[i];
            
            // BZ反应色彩映射: 铈离子红色 ↔ 溴酸根蓝色
            int r = (int)(fmin(255, fmax(0, 255 * u)));
            int gr = (int)(fmin(255, fmax(0, 128 * (u + v))));
            int b = (int)(fmin(255, fmax(0, 255 * v)));
            
            img[y*g.width*3 + x*3 + 0] = (png_byte)r;
            img[y*g.width*3 + x*3 + 1] = (png_byte)gr;
            img[y*g.width*3 + x*3 + 2] = (png_byte)b;
        }
    }
    
    png_set_rows(png, info, row_ptrs);
    png_write_png(png, info, PNG_TRANSFORM_IDENTITY, NULL);
    
    fclose(fp);
    png_destroy_write_struct(&png, &info);
    delete[] row_ptrs; 
    delete[] img;
}

int main(int argc, char* argv[]) {
    srand(42);  // 可复现性
    
    int W = argc > 1 ? atoi(argv[1]) : 200;
    int H = argc > 2 ? atoi(argv[2]) : 200;
    int FRAMES = argc > 3 ? atoi(argv[3]) : 100;
    
    Grid g(W, H);
    
    printf("BZ Reaction Simulator\n");
    printf("蝴蝶效应: 一处化学浓度扰动如何改变全局振荡\n");
    printf("尺寸: %dx%d | 帧数: %d\n", W, H, FRAMES);
    
    for (int f = 0; f < FRAMES; f++) {
        simulateBZ(g, 1);
        if (f % 10 == 0) {
            char buf[64];
            snprintf(buf, sizeof(buf), "bz_frame_%04d.png", f);
            writePNG(buf, g);
            printf("  帧 %d/%d 完成 [%s]\n", f+1, FRAMES, buf);
        }
    }
    
    printf("\n蝴蝶效应演示:\n");
    printf("  第100步时在中心施加一个微小扰动(+0.5)\n");
    printf("  这个扰动会逐渐扩散并改变整个反应的模式\n");
    printf("  就像蝴蝶扇动翅膀引发龙卷风一样\n");
    
    return 0;
}
