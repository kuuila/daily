// ============================================================
// 🦋 洛伦兹吸引子 · 蝴蝶效应可视化
//   Lorenz Attractor — Two trajectories, one flap apart
//
//   Edward Lorenz, 1963: "Predictability: Does the Flap
//   of a Butterfly's Wings in Brazil Set Off a Tornado
//   in Texas?"
//
//   The Lorenz attractor demonstrates SENSITIVE DEPENDENCE
//   ON INITIAL CONDITIONS — the essence of chaos.
// ============================================================
#include <iostream>
#include <fstream>
#include <cmath>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>

// Lorenz system parameters (classic chaos parameters)
const double SIGMA = 10.0;
const double RHO   = 28.0;
const double BETA  = 8.0 / 3.0;
const double DT    = 0.005;
const int    STEPS = 60000;

// Image
const int W = 600;
const int H = 600;

// Scale: map Lorenz attractor region to image
const double XMIN = -24.0, XMAX = 24.0;
const double ZMIN =  2.0, ZMAX = 58.0;

// ── Lorenz derivatives ──────────────────────────────────
void lorenz(double x, double y, double z, double& dx, double& dy, double& dz) {
    dx = SIGMA * (y - x);
    dy = x * (RHO - z) - y;
    dz = x * y - BETA * z;
}

// ── RK4 integration step ─────────────────────────────────
void rk4(double& x, double& y, double& z, double dt) {
    double k1x, k1y, k1z, k2x, k2y, k2z, k3x, k3y, k3z, k4x, k4y, k4z;
    double k1dx, k1dy, k1dz, k2dx, k2dy, k2dz, k3dx, k3dy, k3dz, k4dx, k4dy, k4dz;

    lorenz(x, y, z, k1dx, k1dy, k1dz);
    k2x = x + 0.5*dt*k1dx; k2y = y + 0.5*dt*k1dy; k2z = z + 0.5*dt*k1dz;
    lorenz(k2x, k2y, k2z, k2dx, k2dy, k2dz);
    k3x = x + 0.5*dt*k2dx; k3y = y + 0.5*dt*k2dy; k3z = z + 0.5*dt*k2dz;
    lorenz(k3x, k3y, k3z, k3dx, k3dy, k3dz);
    k4x = x + dt*k3dx; k4y = y + dt*k3dy; k4z = z + dt*k3dz;
    lorenz(k4x, k4y, k4z, k4dx, k4dy, k4dz);

    x += (dt/6.0) * (k1dx + 2*k2dx + 2*k3dx + k4dx);
    y += (dt/6.0) * (k1dy + 2*k2dy + 2*k3dy + k4dy);
    z += (dt/6.0) * (k1dz + 2*k2dz + 2*k3dz + k4dz);
}

// ── Map world coords to pixel ─────────────────────────────
bool worldToPixel(double x, double z, int& px, int& py) {
    px = int((x - XMIN) / (XMAX - XMIN) * W);
    py = int((z - ZMIN) / (ZMAX - ZMIN) * H);
    return (px >= 0 && px < W && py >= 0 && py < H);
}

// ── Write PPM in binary P6 format ────────────────────────
void writePPM(const std::string& filename,
              const std::vector<std::vector<std::vector<unsigned char>>>& pixels) {
    std::ofstream f(filename, std::ios::binary);
    f << "P6\n" << W << " " << H << "\n255\n";
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            f.write(reinterpret_cast<const char*>(pixels[y][x].data()), 3);
        }
    }
    f.close();
}

// ── Draw a segment on the pixel buffer ────────────────────
void drawSegment(
    std::vector<std::vector<std::vector<unsigned char>>>& pix,
    int x0, int y0, int x1, int y1,
    unsigned char r, unsigned char g, unsigned char b)
{
    // Bresenham
    int dx = std::abs(x1-x0), dy = std::abs(y1-y0);
    int sx = x0<x1 ? 1 : -1, sy = y0<y1 ? 1 : -1;
    int err = dx - dy;
    int cx = x0, cy = y0;
    while (true) {
        if (cx >= 0 && cx < W && cy >= 0 && cy < H) {
            auto& p = pix[cy][cx];
            // Additive blend
            p[0] = std::min(255, int(p[0]) + r);
            p[1] = std::min(255, int(p[1]) + g);
            p[2] = std::min(255, int(p[2]) + b);
        }
        if (cx == x1 && cy == y1) break;
        int e2 = 2*err;
        if (e2 > -dy) { err -= dy; cx += sx; }
        if (e2 <  dx) { err += dx; cy += sy; }
    }
}

// ── Gaussian-ish glow point ──────────────────────────────
void drawPoint(
    std::vector<std::vector<std::vector<unsigned char>>>& pix,
    int cx, int cy,
    unsigned char r, unsigned char g, unsigned char b, int radius = 2)
{
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            int d2 = dx*dx + dy*dy;
            float falloff = std::exp(-float(d2) / (2.0f * 0.8f));
            int px = cx + dx, py = cy + dy;
            if (px < 0 || px >= W || py < 0 || py >= H) continue;
            float scale = 0.4f + 0.6f * falloff;
            auto& p = pix[py][px];
            p[0] = std::min(255, int(p[0] + r * scale));
            p[1] = std::min(255, int(p[1] + g * scale));
            p[2] = std::min(255, int(p[2] + b * scale));
        }
    }
}

int main(int argc, char* argv[]) {
    int frames = (argc > 1) ? std::atoi(argv[1]) : 90;
    std::string prefix = (argc > 2) ? argv[2] : "lorenz";

    // Two trajectories — initial conditions differ by ONE FLUTTER
    double ax = 1.0, ay = 1.0, az = 1.0;          // Trajectory A
    double bx = 1.0, by = 1.0, bz = 1.0 + 0.0001; // Trajectory B (Brazil flutter!)

    std::cout << "🦋 Lorenz Butterfly Effect — Two trajectories diverge from one flutter\n";
    std::cout << "   A: (" << ax << ", " << ay << ", " << az << ")\n";
    std::cout << "   B: (" << bx << ", " << by << ", " << bz << ")  [diff: 0.0001]\n\n";

    int skip = 500; // Skip transient

    for (int f = 0; f < frames; f++) {
        // Pixel buffer (black background)
        std::vector pix(H, std::vector(W, std::vector<unsigned char>(3, 0)));

        // Warm up: evolve both trajectories
        for (int i = 0; i < skip; i++) {
            rk4(ax, ay, az, DT);
            rk4(bx, by, bz, DT);
        }

        // Collect path points for this frame
        // Show progressively more of the trajectory
        int stepsShown = (f + 1) * (STEPS / frames);
        if (stepsShown > STEPS) stepsShown = STEPS;

        // Trajectory A — cyan/blue (the "Brazil butterfly")
        double Pax = ax, Pay = ay, Paz = az;
        int ppxA = -1, ppyA = -1;
        for (int i = 0; i < stepsShown; i++) {
            int ix, iy;
            if (worldToPixel(Pax, Paz, ix, iy)) {
                if (ppxA >= 0) {
                    unsigned char cr = 0;
                    unsigned char cg = static_cast<unsigned char>(120 + 135 * i / stepsShown);
                    unsigned char cb = 255;
                    drawSegment(pix, ppxA, ppyA, ix, iy, cr, cg, cb);
                }
                ppxA = ix; ppyA = iy;
            }
            rk4(Pax, Pay, Paz, DT);
        }
        // Current head of A
        int hxA, hyA;
        if (worldToPixel(Pax, Paz, hxA, hyA))
            drawPoint(pix, hxA, hyA, 0, 200, 255, 3);

        // Trajectory B — gold/orange (diverged twin)
        double Pbx = bx, Pby = by, Pbz = bz;
        int ppxB = -1, ppyB = -1;
        for (int i = 0; i < stepsShown; i++) {
            int ix, iy;
            if (worldToPixel(Pbx, Pbz, ix, iy)) {
                if (ppxB >= 0) {
                    unsigned char cr = 255, cg = 100 + (unsigned char)(155 * i / stepsShown), cb = 0;
                    drawSegment(pix, ppxB, ppyB, ix, iy, cr, cg, cb);
                }
                ppxB = ix; ppyB = iy;
            }
            rk4(Pbx, Pby, Pbz, DT);
        }
        int hxB, hyB;
        if (worldToPixel(Pbx, Pbz, hxB, hyB))
            drawPoint(pix, hxB, hyB, 255, 180, 0, 3);

        // ── Overlay text labels ──────────────────────────────────
        // (PPM doesn't support text natively, but we write info to console)

        // Compute separation
        double sep = std::sqrt((Pax-Pbx)*(Pax-Pbx) + (Pay-Pby)*(Pay-Pby) + (Paz-Pbz)*(Paz-Pbz));

        std::ostringstream ss;
        ss << prefix << "_frame_" << std::setw(4) << std::setfill('0') << f << ".ppm";
        writePPM(ss.str(), pix);

        std::cout << "\r  Frame " << std::setw(3) << f+1 << "/" << frames
                  << " | Steps: " << stepsShown
                  << " | Divergence: " << std::fixed << std::setprecision(2) << sep
                  << " | " << ss.str() << "  " << std::flush;
    }

    std::cout << "\n\n✅ All frames saved.\n";
    std::cout << "   Convert to PNG:  for f in lorenz_frame_*.ppm; do convert $f ${f%.ppm}.png; done\n";
    std::cout << "   Make GIF:        convert -delay 4 -loop 0 lorenz_frame_*.png lorenz_butterfly.gif\n";
    return 0;
}
