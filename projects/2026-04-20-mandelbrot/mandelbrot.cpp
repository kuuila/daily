// mandelbrot.cpp — Mandelbrot Set: Infinite Refinement at the Edge of Chaos
// Butterfly Effect Philosophy: a single pixel shift at the boundary changes everything
// C++17 + SDL2 | ~300 lines

#include <SDL2/SDL.h>
#include <complex>
#include <vector>
#include <cmath>
#include <string>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <iostream>

using namespace std;
using cd = complex<double>;

const int W = 900;
const int H = 600;
const int MAX_ITER = 512;

// Color palette: ocean deep → fire edge
struct RGB { uint8_t r, g, b; };

static RGB palette(int iter, int max_iter) {
    if (iter == max_iter) return {0, 0, 0};
    double t = pow(iter / (double)max_iter, 0.4);
    // HSB → RGB, hue: 240(blue) → 0(red) via magenta
    double h = 240.0 * (1.0 - t);
    double s = 0.8, v = (iter == max_iter) ? 0.0 : 1.0;
    double c = v * s;
    double x = c * (1 - fabs(fmod(h / 60.0, 2) - 1));
    double m = v - c;
    double r, g, b;
    int hh = int(h) / 60;
    switch (hh) {
        case 0: r=c; g=x; b=0; break;
        case 1: r=x; g=c; b=0; break;
        case 2: r=0; g=c; b=x; break;
        case 3: r=0; g=x; b=c; break;
        case 4: r=x; g=0; b=c; break;
        default: r=c; g=0; b=x; break;
    }
    return {(uint8_t)((r+m)*255), (uint8_t)((g+m)*255), (uint8_t)((b+m)*255)};
}

// Escape count: how fast a point flies away from the set
static int escape(const cd& c, int max_iter) {
    cd z(0, 0);
    for (int i = 0; i < max_iter; i++) {
        if (norm(z) > 4.0) return i;
        z = z * z + c;
    }
    return max_iter;
}

// Map screen pixel → complex plane
static cd screen_to_complex(int px, int py,
                             const cd& center, double zoom) {
    double aspect = (double)W / H;
    double re = center.real() + (px - W/2.0) * zoom * aspect;
    double im = center.imag() + (py - H/2.0) * zoom;
    return cd(re, -im); // flip Y
}

// Render to SDL surface
static void render(SDL_Surface* surf,
                   const cd& center, double zoom,
                   int max_iter,
                   bool& cancelled) {
    Uint32* pixels = (Uint32*)surf->pixels;
    int pitch = surf->pitch / 4;
    #pragma omp parallel for schedule(dynamic, 16)
    for (int py = 0; py < H; py++) {
        if (cancelled) continue;
        for (int px = 0; px < W; px++) {
            cd c = screen_to_complex(px, py, center, zoom);
            int iter = escape(c, max_iter);
            RGB col = palette(iter, max_iter);
            Uint32 pxval = (col.r << surf->format->Rshift)
                         | (col.g << surf->format->Gshift)
                         | (col.b << surf->format->Bshift);
            pixels[py * pitch + px] = pxval;
        }
    }
}

// Print butterfly effect explanation in terminal
static void print_butterfly() {
    cout << "\n";
    cout << "  🦋 MANDELBROT SET — The Butterfly Effect in Complex Plane\n";
    cout << "  ====================================================================\n";
    cout << "  \"A single pixel shift at the boundary changes everything.\"\n";
    cout << "\n";
    cout << "  CONTROLS:\n";
    cout << "  [Click]      Zoom in at point (zoom ×2)\n";
    cout << "  [Right-click] Zoom out (zoom ÷2)\n";
    cout << "  [Z]          Increase max iterations (+64, more detail)\n";
    cout << "  [X]          Decrease max iterations (-64)\n";
    cout << "  [R]          Reset view\n";
    cout << "  [Arrow keys] Pan the view\n";
    cout << "  [Q / ESC]    Quit\n";
    cout << "\n";
    cout << "  BUTTERFLY EFFECT:\n";
    cout << "  The boundary of the Mandelbrot set is infinitely complex.\n";
    cout << "  Tiny perturbations at the edge → completely different escape patterns.\n";
    cout << "  Zoom deep enough and you'll find self-similar copies of the whole set,\n";
    cout << "  each one hanging by a thread of 0.0000001 width.\n";
    cout << "  ====================================================================\n\n";
}

// Save screenshot
static void save_screenshot(SDL_Surface* surf, int screenshot_idx) {
    string filename = "mandelbrot_" + to_string(screenshot_idx) + ".bmp";
    SDL_SaveBMP(surf, filename.c_str());
    cout << "  📸 Screenshot saved: " << filename << "\n";
}

// ASCII art preview (terminal fallback)
static void ascii_preview(const cd& center, double zoom) {
    string chars = " .:-=+*#%@";
    cout << "\n  [ASCII Preview — zoom=" << fixed << setprecision(6) << zoom << "]\n";
    cout << "  +" << string(78, '-') << "+\n";
    for (int py = 0; py < 20; py++) {
        cout << "  |";
        for (int px = 0; px < 78; px++) {
            cd c = screen_to_complex(px * (W/78), py * (H/20), center, zoom);
            int iter = escape(c, 64);
            char ch = chars[min(iter * 9 / 64, 9)];
            cout << ch;
        }
        cout << "|\n";
    }
    cout << "  +" << string(78, '-') << "+\n\n";
}

int main(int argc, char** argv) {
    cout << "\n  Initializing Mandelbrot butterfly effect simulator...\n";

    SDL_Window* win = nullptr;
    SDL_Surface* surf = nullptr;

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        cerr << "  SDL init failed: " << SDL_GetError() << "\n";
        cerr << "  Falling back to ASCII mode.\n";
        cd center(-0.5, 0.0);
        double zoom = 0.005;
        ascii_preview(center, zoom);
        ascii_preview(cd(-1.0, 0.3), zoom * 0.5); // butterfly drift
        ascii_preview(cd(-0.745, 0.113), zoom * 0.1); // seahorse valley
        ascii_preview(cd(-0.101099, 0.956286), zoom * 0.001); // needle point
        return 0;
    }

    win = SDL_CreateWindow("🦋 Mandelbrot — Butterfly Effect",
                           SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                           W, H, SDL_WINDOW_SHOWN);
    surf = SDL_GetWindowSurface(win);

    print_butterfly();

    cd center(-0.5, 0.0);
    double zoom = 0.005;
    int max_iter = MAX_ITER;
    bool cancelled = false;
    bool needs_render = true;
    int screenshot_idx = 0;
    int frame = 0;

    SDL_Event ev;
    while (true) {
        while (SDL_PollEvent(&ev)) {
            switch (ev.type) {
                case SDL_QUIT:
                case SDL_KEYDOWN:
                    if (ev.type == SDL_QUIT) goto done;
                    if (ev.key.keysym.sym == SDLK_q ||
                        ev.key.keysym.sym == SDLK_ESCAPE) goto done;
                    if (ev.key.keysym.sym == SDLK_z) {
                        max_iter = min(max_iter + 64, 4096);
                        needs_render = true;
                        cout << "  🔍 max_iter = " << max_iter << "\n";
                    }
                    if (ev.key.keysym.sym == SDLK_x) {
                        max_iter = max(max_iter - 64, 64);
                        needs_render = true;
                        cout << "  🔍 max_iter = " << max_iter << "\n";
                    }
                    if (ev.key.keysym.sym == SDLK_r) {
                        center = cd(-0.5, 0.0);
                        zoom = 0.005;
                        needs_render = true;
                    }
                    if (ev.key.keysym.sym == SDLK_s) {
                        save_screenshot(surf, screenshot_idx++);
                    }
                    if (ev.key.keysym.sym == SDLK_a) {
                        ascii_preview(center, zoom);
                    }
                    // Arrow key panning
                    {
                        double pan_step = zoom * 50;
                        if (ev.key.keysym.sym == SDLK_LEFT)
                            { center = cd(center.real() - pan_step, center.imag()); needs_render = true; }
                        if (ev.key.keysym.sym == SDLK_RIGHT)
                            { center = cd(center.real() + pan_step, center.imag()); needs_render = true; }
                        if (ev.key.keysym.sym == SDLK_UP)
                            { center = cd(center.real(), center.imag() + pan_step); needs_render = true; }
                        if (ev.key.keysym.sym == SDLK_DOWN)
                            { center = cd(center.real(), center.imag() - pan_step); needs_render = true; }
                    }
                    break;
                case SDL_MOUSEBUTTONDOWN: {
                    int mx = ev.button.x, my = ev.button.y;
                    cd target = screen_to_complex(mx, my, center, zoom);
                    if (ev.button.button == SDL_BUTTON_LEFT) {
                        zoom *= 0.5;
                        center = target;
                        cout << "  🔍 Zoom in: " << fixed << setprecision(8) << zoom
                             << "  center=(" << center.real() << ", " << center.imag() << ")\n";
                    } else if (ev.button.button == SDL_BUTTON_RIGHT) {
                        zoom *= 2.0;
                        cout << "  🔍 Zoom out: " << fixed << setprecision(8) << zoom << "\n";
                    }
                    needs_render = true;
                    break;
                }
                case SDL_WINDOWEVENT:
                    if (ev.window.event == SDL_WINDOWEVENT_EXPOSED)
                        needs_render = true;
                    break;
            }
        }

        if (needs_render) {
            auto t0 = chrono::high_resolution_clock::now();
            render(surf, center, zoom, max_iter, cancelled);
            auto t1 = chrono::high_resolution_clock::now();
            double ms = chrono::duration<double, milli>(t1-t0).count();
            SDL_UpdateWindowSurface(win);
            cout << "  [" << setw(4) << ++frame << "] "
                 << "rendered in " << fixed << setprecision(1) << ms << "ms | "
                 << "zoom=" << scientific << setprecision(3) << zoom
                 << " | iter=" << max_iter
                 << " | center=(" << fixed << setprecision(6)
                 << center.real() << ", " << center.imag() << ")\r" << flush;
            needs_render = false;
        }

        SDL_Delay(16); // ~60fps event poll
    }

done:
    SDL_DestroyWindow(win);
    SDL_Quit();
    cout << "\n\n  🦋 Butterfly effect captured. The set remains infinitely complex.\n";
    cout << "  ====================================================================\n";
    return 0;
}
