
# Baseline Performance Analysis

## Overview

This section documents the performance of the SmogCast serial implementation.

The serial implementation serves as the baseline for evaluating future parallel implementations.

## Simulation Configuration

| Parameter | Value |
|---|---|
| Grid size | 64 × 64 |
| Total grid cells | 4,096 |
| Simulation duration | 48 hours |
| Steps per hour | 25 |
| Total simulation updates | 1,200 |
| Programming language | C++ |
| Execution model | Serial |

## Execution Results

The SmogCast serial simulation was successfully executed using the synthetic dataset.

| Performance Metric | Result |
|---|---:|
| Execution status | Successful |
| Execution time | 0.0893 seconds |
| Final average PM2.5 | 43.0001 µg/m³ |
| Initial records | 4,096 |
| Weather records | 196,608 |
| Final grid records | 4,096 |
| Hourly statistics records | 48 |

## Performance Measurement

The execution time was measured using the C++ steady clock.

The timer starts after the initial pollution dataset has been loaded. Weather data loading during the simulation is included in the measured time. Saving the final output files is excluded.

The recorded execution time represents one successful run in Google Colab. Results may vary depending on the hardware and execution environment.

## Purpose of the Baseline

This serial implementation provides a reference point for future performance comparisons.

The upcoming parallel implementations will be evaluated using:

- Execution time
- Speedup
- Parallel efficiency
- Correctness of simulation results

## Conclusion

The serial SmogCast implementation successfully completed all 48 simulation hours and generated the expected output files.

The measured execution time was 0.0893 seconds. This result will serve as the initial performance reference for the parallel computing stages.
