# WiFi Performance Analysis with NS-3

This repository contains a Computer Networks course project focused on simulating and analyzing Wi-Fi network performance using NS-3.

The project compares different wireless network configurations and studies the effect of Wi-Fi standards and access mechanisms on throughput and overall network performance.

## Overview

The project is implemented in multiple simulation phases.

It analyzes:

- Wi-Fi 5 performance
- Wi-Fi 6 performance
- UORA-based uplink random access
- Throughput comparison
- Network behavior under different configurations
- Performance changes based on simulation parameters

## Project Phases

### Phase 1 — Wi-Fi 5 Simulation

This phase simulates a Wi-Fi 5 network and evaluates its performance under different conditions.

Main focus:

- Wi-Fi 5 configuration
- Throughput measurement
- Basic wireless network simulation

### Phase 2 — Wi-Fi 6 Simulation

This phase extends the simulation to Wi-Fi 6 and compares its behavior with Wi-Fi 5.

Main focus:

- Wi-Fi 6 configuration
- OFDMA-related improvements
- Performance comparison with Wi-Fi 5

### Phase 3 — UORA Simulation

This phase studies UORA behavior in Wi-Fi 6 uplink access.

Main focus:

- Uplink OFDMA Random Access
- Contention-based access
- Throughput evaluation
- Parameter-based comparison

## Technologies

- C++
- NS-3
- Bash scripting
- CSV result generation
- Wireless network simulation
- Computer Networks

## Repository Structure

```text
.
├── codes/
│   ├── phase1_wifi5.cc
│   ├── phase2_wifi6.cc
│   └── phase3_uora.cc
│
├── scripts/
│   ├── run_phase3_base.sh
│   ├── run_phase3_compare.sh
│   └── run_phase4_ulpsdu_compare.sh
│
├── outputs/
│   └── simulation result files
│
└── ComputerNetwork_Project2_Report.pdf
```

## Results

Simulation outputs are stored as CSV files inside the `outputs/` directory.

These files are used to compare different network settings and evaluate the performance of each phase.

## Report

The full project report is included in:

```text
ComputerNetwork_Project2_Report.pdf
```

## Academic Context

This project was developed as part of a Computer Networks course assignment.

It is organized here for academic documentation and portfolio presentation.
