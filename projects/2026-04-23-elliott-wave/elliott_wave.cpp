// Elliott Wave Fractal — 蝴蝶效应·市场波浪模拟
// 一致性递归：5浪推动 + 3浪调整，每次分裂放大市场情绪
// Build: g++ -std=c++17 -O2 -o elliott_wave elliott_wave.cpp
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <cmath>
#include <iomanip>
#include <algorithm>
using namespace std;

struct Point { double x, y; };

// 5浪推动序列（上涨）
const vector<pair<double,double>> IMPULSE = {
    {0.0, 0.0},      // 浪1起点
    {1.0, 0.618},    // 浪1终点（弱涨）
    {2.0, 0.382},    // 浪2回调（深回）
    {3.0, 1.0},      // 浪3爆发（最强）
    {4.0, 0.618},    // 浪4回调
    {5.0, 1.618}     // 浪5最后冲刺
};

// ABC调整序列
const vector<pair<double,double>> CORRECTION = {
    {0.0, 1.618},  // A浪下跌
    {1.0, 1.0},    // B浪反弹
    {2.0, 0.382}   // C浪完成
};

vector<Point> waveFractal(double x0, double y0, double scale, int depth, bool impulse) {
    vector<Point> pts;
    const auto& wave = impulse ? IMPULSE : CORRECTION;
    double width = 200.0 * scale;
    double height = 150.0 * scale;

    for (size_t i = 0; i < wave.size(); ++i) {
        double px = x0 + wave[i].first * width;
        double py = y0 - (wave[i].second - 1.0) * height;
        pts.push_back({px, py});

        if (depth > 0 && i > 0 && i < wave.size()) {
            bool subImpulse = impulse ? (i != 2) : (i == 0);
            double subX = x0 + wave[i-1].first * width;
            double subY = y0 - (wave[i-1].second - 1.0) * height;
            double subScale = scale * 0.618;
            auto sub = waveFractal(subX, subY, subScale, depth-1, subImpulse);
            for (size_t j = 1; j < sub.size(); ++j) pts.push_back(sub[j]);
        }
    }
    return pts;
}

string svgHeader(double w, double h) {
    ostringstream s;
    s<<R"(<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 )"<<w<<" "<<h<<R"( width=")"<<w<<R"(" height=")"<<h<<R"(">
<rect width="100%" height="100%" fill="#0a0a0f"/>
<text x="20" y="35" fill="#c0c0c0" font-family="monospace" font-size="14">Elliott Wave Fractal — Butterfly Effect in Markets</text>
<text x="20" y="55" fill="#666" font-family="monospace" font-size="10">蝴蝶效应: 初始情绪×0.0001 → 5浪放大×1.618^5 → 混沌终点</text>
<g stroke-linecap="round" stroke-linejoin="round">)";
    return s.str();
}

string svgFooter() { return "</g></svg>"; }

string wavePath(const vector<Point>& pts, double minX, double minY) {
    ostringstream s;
    s<<fixed<<setprecision(2);
    for(size_t i=0;i<pts.size();++i){
        double x=pts[i].x-minX, y=pts[i].y-minY;
        s<<(i==0?"M":"L")<<x<<" "<<y;
    }
    return s.str();
}

void saveSVG(const vector<Point>& pts, const string& fname, const string& title) {
    double minX=1e9,maxX=-1e9,minY=1e9,maxY=-1e9;
    for(auto& p:pts){minX=min(minX,p.x);maxX=max(maxX,p.x);minY=min(minY,p.y);maxY=max(maxY,p.y);}
    double pad=60, w=maxX-minX+pad*2, h=maxY-minY+pad*2;
    ofstream svg(fname);
    svg<<R"(<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" viewBox=")"<<0<<" "<<0<<" "<<w<<" "<<h<<R"(" width=")"<<w<<R"(" height=")"<<h<<R"(">
<rect width="100%" height="100%" fill="#0a0a0f"/>
<text x="20" y="35" fill="#c0c0c0" font-family="monospace" font-size="14">)"<<title<<R"(</text>
<text x="20" y="55" fill="#666" font-family="monospace" font-size="10">蝴蝶效应: 初始情绪×0.0001 → 5浪放大×1.618^5 → 混沌终点</text>
<g stroke-linecap="round" stroke-linejoin="round">)"<<"\n";

    svg<<R"(<path d=")"<<fixed<<setprecision(2);
    for(size_t i=0;i<pts.size();++i){
        double x=pts[i].x-minX+pad, y=pts[i].y-minY+pad;
        svg<<(i==0?"M":"L")<<x<<" "<<y;
    }
    svg<<R"(" fill="none" stroke="#00e5ff" stroke-width="2.5"/>)"<<"\n";

    // 斐波那契回调线
    double baseY = maxY;
    auto addLine = [&](double pct, const char* color, const char* label) {
        double y = baseY - (pct - 0.382) * (maxY-minY) * 2.5 + pad;
        svg<<"<line x1=\""<<pad<<"\" y1=\""<<y<<"\" x2=\""<<(maxX-minX+pad)<<"\" y2=\""<<y
          <<"\" stroke=\""<<color<<"\" stroke-width=\"1\" stroke-dasharray=\"4,4\" opacity=\"0.6\"/>\n";
        svg<<"<text x=\""<<(maxX-minX+pad+5)<<"\" y=\""<<(y+4)<<"\" fill=\""<<color
          <<"\" font-family=\"monospace\" font-size=\"9\" opacity=\"0.8\">"<<label<<"</text>\n";
    };
    addLine(0.236, "#888", "23.6%");
    addLine(0.382, "#ff9800", "38.2%");
    addLine(0.500, "#ff5722", "50%");
    addLine(0.618, "#e91e63", "61.8%");
    addLine(0.786, "#9c27b0", "78.6%");

    svg<<"</g></svg>\n";
}

void printASCII(const vector<Point>& pts) {
    const int W=110, H=32;
    vector<string> grid(H, string(W,' '));
    double minX=1e9,maxX=-1e9,minY=1e9,maxY=-1e9;
    for(auto& p:pts){minX=min(minX,p.x);maxX=max(maxX,p.x);minY=min(minY,p.y);maxY=max(maxY,p.y);}
    for(size_t i=1;i<pts.size();++i){
        int x1=int((pts[i-1].x-minX)/(maxX-minX+1)*W);
        int y1=int((1-(pts[i-1].y-minY)/(maxY-minY+1))*H);
        int x2=int((pts[i].x-minX)/(maxX-minX+1)*W);
        int y2=int((1-(pts[i].y-minY)/(maxY-minY+1))*H);
        x1=clamp(x1,0,W-1); x2=clamp(x2,0,W-1);
        y1=clamp(y1,0,H-1); y2=clamp(y2,0,H-1);
        if(x1==x2){int y=min(y1,y2);for(;y<=max(y1,y2);y++)grid[y][x1]='*';}
        else{int x=min(x1,x2);for(;x<=max(x1,x2);x++)grid[min(y1,y2)][x]='*';}
    }
    for(int i=0;i<H;i++)cout<<grid[i]<<"\n";
}

int main(int argc, char** argv) {
    bool svg5 = argc>1 && string(argv[1])=="--svg";

    // Level 1: 单个5浪
    auto pts1 = waveFractal(50, 300, 1.0, 0, true);
    cout<<"\n=== Level 1: 5浪推动 ===\n";
    printASCII(pts1);

    // Level 2: 5+3完整周期
    auto pts2 = waveFractal(50, 350, 0.9, 1, true);
    cout<<"\n=== Level 2: 5浪+3浪调整(深度1) ===\n";
    printASCII(pts2);

    if(svg5) {
        // Level 5: 四层分形
        auto pts5 = waveFractal(50, 500, 1.0, 4, true);
        sort(pts5.begin(), pts5.end(), [](auto&a,auto&b){return a.x<b.x;});
        saveSVG(pts5, "/tmp/elliott_level5.svg", "Elliott Wave L5 — 四层分形·蝴蝶效应");
        cout<<"\n✓ SVG saved: /tmp/elliott_level5.svg (pts="<<pts5.size()<<")\n";
    }

    cout<<"\n=== Elliott Wave 蝴蝶效应 ===\n";
    cout<<"  初始冲击: 1个基本浪 × 0.0001\n";
    cout<<"  分形深度: 4层 (1→5→21→89→377子浪)\n";
    cout<<"  放大倍数: 1.618^4 ≈ 6.85×\n";
    cout<<"  斐波那契回调: 23.6% / 38.2% / 50% / 61.8% / 78.6%\n";
    cout<<"\nUsage:\n  ./elliott_wave          ASCII art\n  ./elliott_wave --svg    生成L5分形SVG\n";
    return 0;
}
