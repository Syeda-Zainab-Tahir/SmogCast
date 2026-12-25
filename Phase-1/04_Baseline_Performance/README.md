# Baseline Performance Analysis

## Overview

This section measures the SmogCast serial implementation (`03_Serial_Baseline/src/serial.cpp`) in detail. It answers four questions that the parallel phases (OpenMP, MPI, CUDA) depend on:

1. How long does the serial program take, and how stable is that number?
2. Where does the time go?
3. How much speedup is possible at all (Amdahl's law)?
4. Is the 64 × 64 grid big enough for parallelism to pay off?

The final average PM2.5 of **43.0001 µg/m³** is reproduced exactly on every run, so it also serves as the correctness reference for all parallel versions.

## Simulation Configuration

| Parameter | Value |
|---|---|
| Grid size | 64 × 64 |
| Total grid cells | 4,096 |
| Simulation duration | 48 hours |
| Steps per hour | 25 |
| Total simulation steps | 1,200 |
| Cell updates per run | 4,915,200 (4,096 × 1,200) |
| Programming language | C++17 |
| Execution model | Serial (single thread) |

## First Run (Google Colab)

| Performance Metric | Result |
|---|---:|
| Execution status | Successful |
| Execution time (simulation loop) | 0.0893 seconds |
| Final average PM2.5 | 43.0001 µg/m³ |
| Initial records | 4,096 |
| Weather records | 196,608 |
| Final grid records | 4,096 |
| Hourly statistics records | 48 |

This was a single run with unknown compiler flags, so it was repeated under controlled conditions below.

## Test Environment

| Item | Value |
|---|---|
| CPU | Intel Core i7-8650U @ 1.90 GHz |
| CPU limit | 1 CPU (Docker `--cpus=1`) |
| Compiler | GCC 14.4.0, `-std=c++17` |
| Optimisation levels | `-O0`, `-O2`, `-O3` |
| Runs per configuration | 10 (mean and standard deviation reported) |
| Input data | `03_Serial_Baseline/data` (unchanged) |

## Measurement Method

`serial.cpp` starts its timer **after** both input files are loaded and stops it before the output files are saved. So its "Execution time" covers only the 48-hour simulation loop (grid updates, hourly statistics and console output). Loading the weather data is **not** included.

To see the whole picture, `benchmark/serial_profiled.cpp` contains the same simulation code with a timer around every phase. Only `main()` differs, and the result is identical (43.0001 µg/m³).

To reproduce all numbers:

```sh
cd Phase-1/04_Baseline_Performance/benchmark
sh run_benchmarks.sh          # needs g++; raw results go to results/
```

## Results

### 1. Execution time of the simulation loop (10 runs)

| Build | Mean (s) | Std. dev. (s) | Min (s) | Max (s) |
|---|---:|---:|---:|---:|
| `serial.cpp` as submitted, `-O2` | 0.0606 | 0.0053 | 0.0550 | 0.0714 |
| Profiled, `-O0` | 0.4827 | 0.0476 | 0.4381 | 0.5657 |
| Profiled, `-O2` | 0.0603 | 0.0056 | 0.0512 | 0.0682 |
| Profiled, `-O3` | 0.0369 | 0.0032 | 0.0333 | 0.0445 |

- With `-O2` the loop takes **0.060 s** (about 12 ns per cell update). Colab's 0.0893 s is in the same range.
- Compiler flags change the result by up to **13×** (`-O0` vs `-O3`). **All parallel versions must be compiled with the same flags as the baseline (`-O2`)**; otherwise the speedup numbers are meaningless.
- Run-to-run variation is about 9%, so single runs are not reliable. Report the mean of at least 10 runs.

### 2. Where the time goes (whole program, `-O2`, mean of 10 runs)

| Phase | Time (s) | Share of total |
|---|---:|---:|
| Read `initial_conditions.csv` | 0.0067 | 1.2% |
| **Read `hourly_forcing.csv` (196,608 rows, 7.6 MB)** | **0.4912** | **85.4%** |
| Simulation loop | 0.0603 | 10.5% |
|   ↳ grid update (`updateGrid` + swap) | 0.0597 | 10.4% |
|   ↳ hourly min / max / average | 0.0006 | 0.1% |
|   ↳ console output | < 0.0001 | 0.0% |
| Save output files | 0.0135 | 2.3% |
| **Total** | **0.5751** | 100% |

Two findings:

- **Reading the weather CSV takes 8 times longer than the simulation itself.** Text parsing (`getline`, `stringstream`, `stod`) dominates the program.
- Inside the simulation loop, **`updateGrid` is 99% of the time**. It is the part to parallelise.

### 3. Maximum possible speedup (Amdahl's law)

Amdahl's law: speedup on *p* cores = 1 / ((1 − f) + f / p), where *f* is the share of time that runs in parallel.

| What is parallelised | f | 4 cores | 8 cores | Upper limit |
|---|---:|---:|---:|---:|
| Simulation loop only, measured on the **whole program** | 0.105 | 1.08× | 1.10× | **1.12×** |
| `updateGrid` only, measured on the **simulation loop** | 0.990 | 3.88× | 7.48× | 100× |

If speedup is measured on the whole program, even perfect parallel code can never be more than 1.12× faster, because file reading stays serial. Therefore:

- **Speedup and efficiency in later phases are measured on the simulation loop**, the same region `serial.cpp` already times. File I/O is reported separately.
- If end-to-end time matters, the weather data should be converted once to a binary file, or read in parallel (for example each MPI rank reading only its own rows).

### 4. Problem size: is 64 × 64 big enough? (`benchmark/scaling.cpp`, `-O2`, 3 runs each)

The same update kernel was run on larger grids filled with seeded synthetic values (the CSV dataset only exists for 64 × 64).

| Grid | Cells | Simulation time (s) | Time per cell update (ns) | Time vs 64 × 64 |
|---|---:|---:|---:|---:|
| 64 × 64 | 4,096 | 0.088 | 17.8 | 1× |
| 128 × 128 | 16,384 | 0.282 | 14.3 | 3.2× |
| 256 × 256 | 65,536 | 1.086 | 13.8 | 12.4× |
| 512 × 512 | 262,144 | 4.875 | 15.5 | 55.6× |
| 1024 × 1024 | 1,048,576 | 19.657 | 15.6 | 224× |

- Time grows linearly with the number of cells (O(N²) for an N × N grid). The cost per cell stays at about 14–18 ns, with no sudden slowdown observed up to 1024 × 1024.
- On 64 × 64, one time step takes only about **50 µs** (0.060 s / 1,200 steps). Typical parallel overheads are of the same order: a few microseconds per OpenMP parallel region, several to tens of microseconds per MPI halo exchange, and about 5–10 µs per CUDA kernel launch, plus copying the grid back for the hourly statistics. These costs will eat most of the gain on 64 × 64.
- **Plan:** report results on 64 × 64 (the real dataset), and also on 256 × 256, 512 × 512 and 1024 × 1024, where parallel versions have enough work per step to show real speedup.

### 5. Memory footprint

| Data | Size |
|---|---:|
| Pollution grids (2 × 4,096 doubles) | 64 KB |
| Weather for 48 hours (196,608 × 3 doubles) | 4.5 MB |

The grids fit in the CPU's L2 cache. The weather data is the largest structure, and only one hour (96 KB) is used at a time. For CUDA, the grids can stay on the GPU for the whole run; only one hour of weather needs to be copied per hour.

## Implications for the Parallel Phases

| Finding | Consequence |
|---|---|
| `updateGrid` is 99% of the simulation loop | Parallelise the row/column loops of `updateGrid`; cells are independent within a step |
| Each step reads only the previous grid (double buffering) | No race conditions inside a step; synchronise once per step (OpenMP barrier, MPI halo exchange, CUDA kernel boundary) |
| Hourly statistics are 1% | Use a reduction (OpenMP `reduction`, `MPI_Reduce`, CUDA reduction) rather than leaving them serial |
| File reading is 85% of the whole program | Measure speedup on the simulation loop; treat I/O separately |
| 64 × 64 is small (≈ 50 µs per step) | Also test larger grids to show scalability |
| Compiler flags change time by 13× | Use `-O2` for the baseline and every parallel version |
| Final average PM2.5 = 43.0001 µg/m³ | Every parallel version must reproduce this value (and `final_grid.csv`) to within rounding |

## Baseline Reference Values

These are the numbers future phases compare against:

| Metric | Value |
|---|---:|
| Serial simulation time, 64 × 64, `-O2` | **0.0603 s** (± 0.0056) |
| Serial whole-program time, 64 × 64, `-O2` | 0.575 s |
| Serial simulation time, 256 × 256 / 512 × 512 / 1024 × 1024 | 1.09 s / 4.87 s / 19.66 s |
| Final average PM2.5 (64 × 64 dataset) | 43.0001 µg/m³ |

Speedup = serial time / parallel time. Parallel efficiency = speedup / number of cores (or processes).

## Folder Contents

- `README.md`: this analysis.
- `benchmark/serial_profiled.cpp`: the serial program with a timer on every phase.
- `benchmark/scaling.cpp`: the same update kernel on N × N grids.
- `benchmark/run_benchmarks.sh`: builds and runs everything.
- `benchmark/results/`: raw output of every run.

## Conclusion

The serial baseline is correct and repeatable: every run produces a final average PM2.5 of 43.0001 µg/m³. The simulation loop takes 0.060 s with `-O2`, and 99% of that is the grid update, which is fully parallel within each time step. However, reading the 7.6 MB weather CSV takes 85% of the whole program, so speedup must be measured on the simulation loop, and the 64 × 64 grid is too small on its own to show the benefit of MPI or CUDA. The parallel phases will therefore parallelise `updateGrid` and the hourly statistics, compile with `-O2`, check results against 43.0001 µg/m³, and report speedup and efficiency on both the 64 × 64 dataset and larger grids.
