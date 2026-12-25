#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <chrono>
#include <iomanip>
#include <algorithm>

using namespace std;

// SmogCast - Serial Baseline, profiled build (Phase 1, Section 4)
// Same simulation code as 03_Serial_Baseline/src/serial.cpp.
// Only main() differs: it times every phase separately and can
// silence the per-hour console output (pass --quiet).

// Grid and dataset settings
const int ROWS = 64;
const int COLS = 64;
const int HOURS = 48;

// Simulation settings
const int STEPS_PER_HOUR = 25;
const double TIME_STEP = 144.0;
const double CELL_SIZE = 1000.0;

// Model assumptions
const double DIFFUSION = 50.0;
const double DECAY_RATE = 1.0 / 86400.0;

// Grid convention:
// Increasing column = positive horizontal direction.
// Increasing row = positive vertical direction.
// Wind U represents horizontal wind.
// Wind V represents vertical wind.
// Edges use a zero-gradient boundary condition.

struct Weather {
    double emission = 0.0;
    double windU = 0.0;
    double windV = 0.0;
};

using Grid = vector<vector<double>>;

using HourlyWeather = vector<vector<Weather>>;

// Split a CSV line into individual values
vector<string> splitCSV(const string& line) {

    vector<string> values;
    stringstream lineData(line);
    string value;

    while (getline(lineData, value, ',')) {
        values.push_back(value);
    }

    return values;
}

// Load initial pollution data
bool readInitialData(Grid& currentGrid) {

    ifstream file("initial_conditions.csv");

    if (!file.is_open()) {
        cout << "Cannot open initial_conditions.csv\n";
        return false;
    }

    string line;
    getline(file, line);

    vector<vector<bool>> found(
        ROWS, vector<bool>(COLS, false)
    );

    int records = 0;

    while (getline(file, line)) {

        if (line.empty()) continue;

        vector<string> values = splitCSV(line);

        if (values.size() != 3) {
            cout << "Invalid initial data row.\n";
            return false;
        }

        try {

            int row = stoi(values[0]);
            int col = stoi(values[1]);
            double pollution = stod(values[2]);

            if (row < 0 || row >= ROWS ||
                col < 0 || col >= COLS ||
                !isfinite(pollution) || pollution < 0) {
                cout << "Invalid initial pollution value.\n";
                return false;
            }

            if (found[row][col]) {
                cout << "Duplicate initial grid cell.\n";
                return false;
            }

            currentGrid[row][col] = pollution;
            found[row][col] = true;
            records++;

        }
        catch (...) {
            cout << "Error reading initial data.\n";
            return false;
        }
    }

    return records == ROWS * COLS;
}

// Load all hourly weather and emission data once


bool readWeatherData(HourlyWeather& weather) {

    ifstream file("hourly_forcing.csv");

    if (!file.is_open()) {
        cout << "Cannot open hourly_forcing.csv\n";
        return false;
    }

    string line;
    getline(file, line); // Skip CSV heading

    vector<vector<bool>> found(
        HOURS, vector<bool>(ROWS * COLS, false)
    );

    int records = 0;
    int lineNumber = 1;

    while (getline(file, line)) {

        lineNumber++;

        if (line.empty()) continue;

        vector<string> values = splitCSV(line);

        if (values.size() != 8) {
            cout << "Invalid weather row at line "
                 << lineNumber << "\n";
            cout << "Number of columns found: "
                 << values.size() << "\n";
            return false;
        }

        try {

            int hour = stoi(values[0]);
            int row = stoi(values[1]);
            int col = stoi(values[2]);

            double emission = stod(values[3]);
            double windU = stod(values[4]);
            double windV = stod(values[5]);

            double temperature = stod(values[6]);
            double humidity = stod(values[7]);

            if (hour < 0 || hour >= HOURS ||
                row < 0 || row >= ROWS ||
                col < 0 || col >= COLS) {
                cout << "Invalid coordinates at line "
                     << lineNumber << "\n";
                return false;
            }

            if (!isfinite(emission) ||
                !isfinite(windU) ||
                !isfinite(windV) ||
                !isfinite(temperature) ||
                !isfinite(humidity) ||
                emission < 0) {
                cout << "Invalid values at line "
                     << lineNumber << "\n";
                return false;
            }

            int position = row * COLS + col;

            if (found[hour][position]) {
                cout << "Duplicate record at line "
                     << lineNumber << "\n";
                return false;
            }

            weather[hour][position] = {
                emission, windU, windV
            };

            found[hour][position] = true;
            records++;

        }
        catch (const exception& error) {

            cout << "Error at CSV line "
                 << lineNumber << ": "
                 << error.what() << "\n";

            return false;
        }
    }

    file.close();

    if (records != HOURS * ROWS * COLS) {
        cout << "Missing weather records.\n";
        cout << "Expected: "
             << HOURS * ROWS * COLS << "\n";
        cout << "Found: " << records << "\n";
        return false;
    }

    cout << "Weather records loaded: "
         << records << "\n";

    return true;
}


// Get a neighbouring cell.
// Values outside the grid use the nearest edge cell.
double getValue(
    const Grid& grid,
    int row,
    int col
) {

    row = max(0, min(row, ROWS - 1));
    col = max(0, min(col, COLS - 1));

    return grid[row][col];
}

// Calculate the next pollution grid
void updateGrid(
    const Grid& currentGrid,
    Grid& nextGrid,
    const vector<Weather>& weather
) {

    for (int row = 0; row < ROWS; row++) {

        for (int col = 0; col < COLS; col++) {

            double pollution = currentGrid[row][col];

            double left = getValue(
                currentGrid, row, col - 1
            );

            double right = getValue(
                currentGrid, row, col + 1
            );

            double top = getValue(
                currentGrid, row - 1, col
            );

            double bottom = getValue(
                currentGrid, row + 1, col
            );

            int position = row * COLS + col;

            double windU = weather[position].windU;
            double windV = weather[position].windV;
            double emission = weather[position].emission;

            // Horizontal wind movement
            double changeX;

            if (windU >= 0) {
                changeX = (pollution - left) / CELL_SIZE;
            }
            else {
                changeX = (right - pollution) / CELL_SIZE;
            }

            // Vertical wind movement
            double changeY;

            if (windV >= 0) {
                changeY = (pollution - top) / CELL_SIZE;
            }
            else {
                changeY = (bottom - pollution) / CELL_SIZE;
            }

            double windEffect =
                windU * changeX + windV * changeY;

            // Diffusion between neighbouring cells
            double diffusion =
                DIFFUSION *
                (left + right + top + bottom - 4 * pollution)
                / (CELL_SIZE * CELL_SIZE);

            // Convert hourly emissions to per-second rate
            double emissionRate = emission / 3600.0;

            // Pollution decay
            double decay = DECAY_RATE * pollution;

            // Calculate new pollution concentration
            double newPollution =
                pollution + TIME_STEP *
                (diffusion - windEffect - decay + emissionRate);

            if (!isfinite(newPollution)) {
                newPollution = 0.0;
            }

            nextGrid[row][col] = max(0.0, newPollution);
        }
    }
}

// Calculate average pollution
double calculateAverage(const Grid& grid) {

    double total = 0.0;

    for (const auto& row : grid) {
        for (double value : row) {
            total += value;
        }
    }

    return total / (ROWS * COLS);
}

// Save the final pollution grid
bool saveResults(const Grid& grid) {

    ofstream file("final_grid.csv");

    if (!file.is_open()) return false;

    file << fixed << setprecision(4);
    file << "row,col,pm25_ug_m3\n";

    for (int row = 0; row < ROWS; row++) {

        for (int col = 0; col < COLS; col++) {

            file << row << ","
                 << col << ","
                 << grid[row][col] << "\n";
        }
    }

    return true;
}

// Save hourly pollution statistics
bool saveHourlyStatistics(
    const vector<double>& averages,
    const vector<double>& minimums,
    const vector<double>& maximums
) {

    ofstream file("hourly_statistics.csv");

    if (!file.is_open()) return false;

    file << "hour,average_pm25,min_pm25,max_pm25\n";
    file << fixed << setprecision(4);

    for (int hour = 0; hour < HOURS; hour++) {

        file << hour + 1 << ","
             << averages[hour] << ","
             << minimums[hour] << ","
             << maximums[hour] << "\n";
    }

    return true;
}

// Main program (profiled)
int main(int argc, char* argv[]) {

    bool quiet = (argc > 1 && string(argv[1]) == "--quiet");

    using Clock = chrono::steady_clock;
    auto seconds = [](Clock::time_point a, Clock::time_point b) {
        return chrono::duration<double>(b - a).count();
    };

    auto programStart = Clock::now();

    Grid currentGrid(ROWS, vector<double>(COLS, 0.0));
    Grid nextGrid(ROWS, vector<double>(COLS, 0.0));
    HourlyWeather weather(HOURS, vector<Weather>(ROWS * COLS));

    auto t0 = Clock::now();
    if (!readInitialData(currentGrid)) return 1;
    auto t1 = Clock::now();
    if (!readWeatherData(weather)) return 1;
    auto t2 = Clock::now();

    vector<double> averages(HOURS), minimums(HOURS), maximums(HOURS);

    double updateTime = 0.0;   // updateGrid + swap
    double statsTime = 0.0;    // hourly min / max / average
    double printTime = 0.0;    // "Completed hour" console output

    auto simStart = Clock::now();

    for (int hour = 0; hour < HOURS; hour++) {

        auto a = Clock::now();
        for (int step = 0; step < STEPS_PER_HOUR; step++) {
            updateGrid(currentGrid, nextGrid, weather[hour]);
            currentGrid.swap(nextGrid);
        }
        auto b = Clock::now();

        double minimum = currentGrid[0][0];
        double maximum = currentGrid[0][0];
        for (const auto& row : currentGrid) {
            for (double value : row) {
                minimum = min(minimum, value);
                maximum = max(maximum, value);
            }
        }
        averages[hour] = calculateAverage(currentGrid);
        minimums[hour] = minimum;
        maximums[hour] = maximum;
        auto c = Clock::now();

        if (!quiet) {
            cout << "Completed hour " << hour + 1 << " of " << HOURS << "\n";
        }
        auto d = Clock::now();

        updateTime += seconds(a, b);
        statsTime += seconds(b, c);
        printTime += seconds(c, d);
    }

    auto simEnd = Clock::now();

    if (!saveResults(currentGrid)) return 1;
    if (!saveHourlyStatistics(averages, minimums, maximums)) return 1;

    auto programEnd = Clock::now();

    // One machine-readable line: all times in seconds
    cout << fixed << setprecision(6);
    cout << "PROFILE"
         << " read_initial=" << seconds(t0, t1)
         << " read_weather=" << seconds(t1, t2)
         << " simulation=" << seconds(simStart, simEnd)
         << " update=" << updateTime
         << " stats=" << statsTime
         << " print=" << printTime
         << " save=" << seconds(simEnd, programEnd)
         << " total=" << seconds(programStart, programEnd)
         << " final_avg=" << setprecision(4) << calculateAverage(currentGrid)
         << "\n";

    return 0;
}
