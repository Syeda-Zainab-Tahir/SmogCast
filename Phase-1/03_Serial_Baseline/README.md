
# Serial Baseline Implementation

## Overview

This folder contains the serial implementation of SmogCast, an air quality simulation system designed to simulate PM2.5 pollution dispersion over a 64 x 64 grid representing a Lahore-inspired area.

The simulation runs for 48 hours using synthetic pollution, weather, and emission datasets.

## Implementation Details

- Programming language: C++
- Grid size: 64 x 64
- Simulation duration: 48 hours
- Steps per hour: 25
- Total simulation updates: 1200
- Execution model: Serial (single-threaded)

## Input Data

The simulation uses the following input files:

- initial_conditions.csv: Initial PM2.5 pollution values.
- hourly_forcing.csv: Hourly emission and weather information.
- metadata.json: Dataset configuration and information.

## Simulation Process

The serial program performs the following operations:

1. Loads initial pollution data.
2. Loads weather and emission data.
3. Calculates pollution movement through wind.
4. Simulates pollution diffusion between neighbouring cells.
5. Applies pollution decay and emission inputs.
6. Updates the pollution grid for each simulation step.
7. Saves the final pollution grid and hourly statistics.

## Output Files

- final_grid.csv: Final PM2.5 concentration for all grid cells.
- hourly_statistics.csv: Hourly average, minimum, and maximum PM2.5 values.

## Baseline Performance

The successful Google Colab execution produced:

- Execution time: 0.0893 seconds
- Final average PM2.5: 43.0001 µg/m³
- Final grid records: 4096
- Hourly statistics records: 48

Execution time represents the recorded run in Google Colab and may vary across hardware and environments.

## Assumptions

- The dataset is synthetic.
- The grid represents a Lahore-inspired area.
- Diffusion, wind movement, emission, and decay are represented using simplified numerical calculations.
- The model is intended for an academic parallel computing project and is not an operational air quality forecasting service.

## Folder Structure

- src/: C++ source code.
- data/: Input datasets and metadata.
- outputs/: Generated simulation results.
