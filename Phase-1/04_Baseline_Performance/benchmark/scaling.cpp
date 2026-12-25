// SmogCast - serial grid-size scaling test (Phase 1, Section 4)
//
// Runs the same update kernel as 03_Serial_Baseline/src/serial.cpp
// (wind transport + diffusion + decay + emission, zero-gradient edges,
// 48 hours x 25 steps) on an N x N grid.
// The CSV dataset only exists for 64 x 64, so this test fills the grid
// with seeded synthetic values in memory (same ranges as the dataset).
// Only the simulation loop is timed; data generation is not.
//
// Usage: ./scaling N

#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <string>

using namespace std;

const int HOURS = 48;
const int STEPS_PER_HOUR = 25;
const double TIME_STEP = 144.0;
const double CELL_SIZE = 1000.0;
const double DIFFUSION = 50.0;
const double DECAY_RATE = 1.0 / 86400.0;

struct Weather { double emission = 0.0, windU = 0.0, windV = 0.0; };
using Grid = vector<vector<double>>;

int ROWS, COLS;

double getValue(const Grid& g, int r, int c) {
    r = max(0, min(r, ROWS - 1));
    c = max(0, min(c, COLS - 1));
    return g[r][c];
}

void updateGrid(const Grid& cur, Grid& next, const vector<Weather>& w) {
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            double p = cur[row][col];
            double left = getValue(cur, row, col - 1);
            double right = getValue(cur, row, col + 1);
            double top = getValue(cur, row - 1, col);
            double bottom = getValue(cur, row + 1, col);
            const Weather& x = w[row * COLS + col];
            double changeX = x.windU >= 0 ? (p - left) / CELL_SIZE : (right - p) / CELL_SIZE;
            double changeY = x.windV >= 0 ? (p - top) / CELL_SIZE : (bottom - p) / CELL_SIZE;
            double windEffect = x.windU * changeX + x.windV * changeY;
            double diffusion = DIFFUSION * (left + right + top + bottom - 4 * p) / (CELL_SIZE * CELL_SIZE);
            double np = p + TIME_STEP * (diffusion - windEffect - DECAY_RATE * p + x.emission / 3600.0);
            if (!isfinite(np)) np = 0.0;
            next[row][col] = max(0.0, np);
        }
    }
}

int main(int argc, char* argv[]) {
    int n = argc > 1 ? stoi(argv[1]) : 64;
    ROWS = COLS = n;

    mt19937 rng(42);
    uniform_real_distribution<double> pm(20.0, 80.0), em(0.5, 3.0),
        wu(1.5, 3.0), wv(0.8, 2.0);

    Grid cur(n, vector<double>(n)), next(n, vector<double>(n));
    for (auto& row : cur) for (double& v : row) v = pm(rng);

    vector<Weather> w(n * n);
    double sim = 0.0;

    for (int hour = 0; hour < HOURS; hour++) {
        for (auto& x : w) x = {em(rng), wu(rng), wv(rng)};   // not timed
        auto a = chrono::steady_clock::now();
        for (int s = 0; s < STEPS_PER_HOUR; s++) {
            updateGrid(cur, next, w);
            cur.swap(next);
        }
        sim += chrono::duration<double>(chrono::steady_clock::now() - a).count();
    }

    double total = 0.0;
    for (auto& row : cur) for (double v : row) total += v;

    double updates = double(n) * n * HOURS * STEPS_PER_HOUR;
    cout << fixed << setprecision(6)
         << "SCALING n=" << n
         << " cells=" << n * n
         << " sim_seconds=" << sim
         << " ns_per_cell_update=" << sim / updates * 1e9
         << " checksum_avg=" << setprecision(4) << total / (n * n) << "\n";
    return 0;
}
