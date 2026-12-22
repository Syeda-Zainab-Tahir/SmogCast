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

// SmogCast - Serial Baseline
// 48-hour PM2.5 pollution simulation.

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

// Main program
int main() {

    Grid currentGrid(
        ROWS, vector<double>(COLS, 0.0)
    );

    Grid nextGrid(
        ROWS, vector<double>(COLS, 0.0)
    );

    HourlyWeather weather(
        HOURS,
        vector<Weather>(ROWS * COLS)
    );

    cout << "Starting SmogCast Serial Simulation\n";

    // Load initial pollution
    if (!readInitialData(currentGrid)) {
        cout << "Initial data loading failed.\n";
        return 1;
    }

    cout << "Initial pollution data loaded.\n";

    // Load weather data once
    if (!readWeatherData(weather)) {
        cout << "Weather data loading failed.\n";
        return 1;
    }

    cout << "Weather data loaded successfully.\n";

    vector<double> averages(HOURS);
    vector<double> minimums(HOURS);
    vector<double> maximums(HOURS);

    auto startTime = chrono::steady_clock::now();

    // Run simulation for 48 hours
    for (int hour = 0; hour < HOURS; hour++) {

        // Perform 25 updates per hour
        for (int step = 0; step < STEPS_PER_HOUR; step++) {

            updateGrid(
                currentGrid,
                nextGrid,
                weather[hour]
            );

            currentGrid.swap(nextGrid);
        }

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

        cout << "Completed hour "
             << hour + 1 << " of " << HOURS << "\n";
    }

    auto endTime = chrono::steady_clock::now();

    double executionTime =
        chrono::duration<double>(
            endTime - startTime
        ).count();

    // Save results
    if (!saveResults(currentGrid)) {
        cout << "Could not save final_grid.csv\n";
        return 1;
    }

    if (!saveHourlyStatistics(
        averages, minimums, maximums
    )) {
        cout << "Could not save hourly_statistics.csv\n";
        return 1;
    }

    cout << "\nSimulation completed!\n";

    cout << fixed << setprecision(4);

    cout << "Execution time: "
         << executionTime << " seconds\n";

    cout << "Final average PM2.5: "
         << calculateAverage(currentGrid) << "\n";

    cout << "Final results saved in final_grid.csv\n";
    cout << "Hourly statistics saved in hourly_statistics.csv\n";

    return 0;
}
