# Contribution Log

This section records who did what in Phase 1 of SmogCast.

## Team Members

| Name | Roll Number | Section(s) |
|---|---|---|
| Ayesha Rafi | F2023266398 | 1. Problem Analysis, 2. Dependency Analysis and Decomposition |
| Syeda Zainab Tahir | F2023266394 | 3. Serial Baseline |
| Hurr Ali | F2023065058 | 4. Baseline Performance Analysis, 5. Contribution Log |

## Individual Contributions

### Ayesha Rafi (F2023266398): Section 1, Problem Analysis, and Section 2, Dependency Analysis and Decomposition

- Section 1: problem definition, objectives, stakeholders, functional and non-functional requirements, constraints and assumptions.
- Section 2: problem decomposition, dependency analysis, data partitioning, communication requirements, and the OpenMP, MPI and CUDA design.
- Status: in progress.

### Syeda Zainab Tahir (F2023266394): Section 3, Serial Baseline

- Set up the repository and the Phase 1 folder structure.
- Wrote the synthetic dataset generator (`data/generate_smogcast_dataset.py`, seed 42) and generated the 64 × 64 Lahore-inspired dataset: initial PM2.5 conditions and 48 hours of emission and weather data (196,608 records).
- Implemented the serial C++ simulation (`src/serial.cpp`): CSV loading with validation, wind transport, diffusion, decay and emission, zero-gradient boundaries, 48 hours × 25 steps.
- Produced the output files (`final_grid.csv`, `hourly_statistics.csv`) and documented the implementation.
- Ran the first baseline in Google Colab (0.0893 s, final average PM2.5 43.0001 µg/m³).

### Hurr Ali (F2023065058): Section 4, Baseline Performance Analysis, and Section 5, Contribution Log

- Built a profiled version of the serial program that times every phase separately, and a scaling test for grids from 64 × 64 to 1024 × 1024.
- Ran controlled benchmarks (10 runs per configuration, `-O0`, `-O2`, `-O3`) and reported mean and standard deviation.
- Found that reading the weather CSV takes 85% of the program and `updateGrid` takes 99% of the simulation loop.
- Applied Amdahl's law to set the speedup limits and decided how speedup will be measured in the parallel phases.
- Set the baseline reference values and the correctness check (43.0001 µg/m³) for the OpenMP, MPI and CUDA phases.
- Compiled this contribution log.

## Progress Record

| Date | Member | Work |
|---|---|---|
| 2026-12-20 | Syeda Zainab Tahir | Repository and Phase 1 structure created |
| 2026-12-21 | Syeda Zainab Tahir | Dataset generator and synthetic dataset added |
| 2026-12-22 | Syeda Zainab Tahir | Serial implementation, outputs and documentation completed |
| 2026-12-25 | Hurr Ali | Baseline performance analysis and benchmarks completed |
| 2026-12-25 | Hurr Ali | Contribution log compiled |
