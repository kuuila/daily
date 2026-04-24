/**
 * 🦋 Double Pendulum - Chaos Butterfly Effect Simulator
 * 
 * A classic demonstration of sensitive dependence on initial conditions.
 * Two nearly identical pendulums diverge over time, embodying the butterfly effect.
 * 
 * Physics: Lagrangian mechanics with RK4 integration
 * Compile: g++ -O2 -o double_pendulum double_pendulum.cpp -lm
 */

#include <iostream>
#include <cmath>
#include <vector>
#include <fstream>

const double G = 9.81;          // gravity (m/s²)
const double DT = 0.01;         // time step
const double DAMPING = 0.9995;  // slight energy loss

struct State {
    double theta1, theta2;      // angles (rad)
    double omega1, omega2;      // angular velocities
};

struct Config {
    double L1 = 1.0, L2 = 1.0;  // pendulum lengths
    double M1 = 1.0, M2 = 1.0;  // masses
};

// Compute derivatives for RK4
State derivatives(const State& s, const Config& c) {
    double t1 = s.theta1, t2 = s.theta2, w1 = s.omega1, w2 = s.omega2;
    double l1 = c.L1, l2 = c.L2, m1 = c.M1, m2 = c.M2;
    double g = G;
    
    double dt = t2 - t1;
    double sin_dt = sin(dt), cos_dt = cos(dt);
    double sin_t1 = sin(t1), sin_t2 = sin(t2);
    
    double denom = 2*m1 + m2 - m2 * cos(2*dt - 2*t1);
    
    double dw1 = (g*(2*m1 + m2)*sin_t1 
                  + m2*g*sin(t1 - 2*t2) 
                  + 2*sin_dt*m2*(w2*w2*l2 + w1*w1*l1*cos_dt))
                 / (l1 * denom);
                 
    double dw2 = (2*sin_dt * (w1*w1*l1*(m1 + m2) 
                  + g*(m1 + m2)*cos_t1 
                  + w2*w2*l2*m2*cos_dt))
                 / (l2 * denom);
    
    return {w1, w2, dw1, dw2};
}

// RK4 integration step
State rk4(const State& s, const Config& c, double dt) {
    State k1 = derivatives(s, c);
    State s2 = {s.theta1 + k1.theta1*dt/2, s.theta2 + k1.theta2*dt/2,
                s.omega1 + k1.omega1*dt/2, s.omega2 + k1.omega2*dt/2};
    State k2 = derivatives(s2, c);
    State s3 = {s.theta1 + k2.theta1*dt/2, s.theta2 + k2.theta2*dt/2,
                s.omega1 + k2.omega1*dt/2, s.omega2 + k2.omega2*dt/2};
    State k3 = derivatives(s3, c);
    State s4 = {s.theta1 + k3.theta1*dt, s.theta2 + k3.theta2*dt,
                s.omega1 + k3.omega1*dt, s.omega2 + k3.omega2*dt};
    State k4 = derivatives(s4, c);
    
    return {s.theta1 + (k1.theta1 + 2*k2.theta1 + 2*k3.theta1 + k4.theta1)*dt/6,
            s.theta2 + (k1.theta2 + 2*k2.theta2 + 2*k3.theta2 + k4.theta2)*dt/6,
            (s.omega1 + (k1.omega1 + 2*k2.omega1 + 2*k3.omega1 + k4.omega1)*dt/6) * DAMPING,
            (s.omega2 + (k1.omega2 + 2*k2.omega2 + 2*k3.omega2 + k4.omega2)*dt/6) * DAMPING};
}

// Get (x, y) positions of both masses
void positions(const State& s, const Config& c, double& x1, double& y1, double& x2, double& y2) {
    x1 = c.L1 * sin(s.theta1);
    y1 = -c.L1 * cos(s.theta1);
    x2 = x1 + c.L2 * sin(s.theta2);
    y2 = y1 - c.L2 * cos(s.theta2);
}

// Export trajectory as CSV
void exportTrajectory(const std::string& filename, State init1, State init2, 
                     const Config& c, int steps) {
    std::ofstream f(filename);
    f << "t,x1,y1,x2,y2,theta1_diff,theta2_diff\n";
    
    State s1 = init1, s2 = init2;
    
    for (int i = 0; i < steps; i++) {
        double x1, y1, x2, y2, x2b, y2b;
        positions(s1, c, x1, y1, x2, y2);
        positions(s2, c, x1, y1, x2b, y2b);
        
        f << i * DT << "," << x2 << "," << y2 << "," 
          << x2b << "," << y2b << ","
          << fabs(s1.theta1 - s2.theta1) << ","
          << fabs(s1.theta2 - s2.theta2) << "\n";
        
        s1 = rk4(s1, c, DT);
        s2 = rk4(s2, c, DT);
    }
    
    f.close();
    std::cout << "📊 Exported: " << filename << " (" << steps << " steps)\n";
}

void printState(double t, const State& s) {
    int bars = int(fabs(s.theta2) * 20) % 40;
    std::cout << "t=" << t << " |";
    for (int i = 0; i < bars; i++) std::cout << "█";
    std::cout << "| θ2=" << s.theta2 << "rad\n";
}

int main() {
    std::cout << "🦋 Double Pendulum - Chaos Butterfly Effect Simulator\n";
    std::cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n\n";
    
    Config cfg;
    
    // Two pendulums with tiny initial difference (butterfly effect)
    State pendulum1 = {M_PI / 2, M_PI / 2, 0, 0};
    State pendulum2 = {M_PI / 2 + 0.0001, M_PI / 2, 0, 0};  // 0.01° difference!
    
    std::cout << "Initial angle difference: 0.0001 rad (~0.006°)\n";
    std::cout << "Watch them diverge over time...\n\n";
    
    // ASCII animation
    const int W = 60, H = 20;
    for (int frame = 0; frame < 100; frame++) {
        pendulum1 = rk4(pendulum1, cfg, DT * 10);
        pendulum2 = rk4(pendulum2, cfg, DT * 10);
        
        double x1, y1, x2, y2;
        positions(pendulum1, cfg, x1, y1, x2, y2);
        
        // Simple dot trail visualization
        std::cout << "\033[2J\033[H";
        std::cout << "Frame " << frame*10 << " | Divergence: " 
                  << fabs(pendulum1.theta2 - pendulum2.theta2) << " rad\n\n";
        
        int px = int((x2 + 2) * W / 4);
        int py = int((2 - y2) * H / 4);
        px = std::max(0, std::min(W-1, px));
        py = std::max(0, std::min(H-1, py));
        
        for (int y = 0; y < H; y++) {
            for (int x = 0; x < W; x++) {
                if (y == py && x == px) std::cout << "●";
                else std::cout << "·";
            }
            std::cout << "\n";
        }
        
        if (frame % 10 == 0) {
            printState(frame * DT * 10, pendulum1);
        }
    }
    
    // Export CSV for analysis
    State export1 = {M_PI / 2, M_PI / 2, 0, 0};
    State export2 = {M_PI / 2 + 0.0001, M_PI / 2, 0, 0};
    exportTrajectory("trajectory.csv", export1, export2, cfg, 10000);
    
    std::cout << "\n✅ Chaos is deterministic yet unpredictable.\n";
    std::cout << "   Tiny differences → wildly different outcomes.\n";
    std::cout << "   That's the butterfly effect. 🦋\n";
    
    return 0;
}
