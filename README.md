# NeuroStack: AI-Driven TCP Congestion Control

## Overview
NeuroStack is a hybrid network stack that bypasses the OS kernel (using Raw Sockets in C++) to implement a custom TCP handshake. It integrates with a Python-based AI "Brain" (Random Forest Regressor) to predict network latency in real-time and proactively manage congestion.

## Architecture
* **The Body (C++):** Handles raw TCP packet construction, checksum calculation, and wire-level transmission.
* **The Brain (Python):** Monitors RTT (Round Trip Time) trends and predicts future latency spikes using a Rolling Window mechanism.
* **The Interface:** A shared memory IPC (via file streams) allows the C++ stack to query the AI model before every packet transmission.

## Features
* **Kernel Bypass:** Direct interaction with `SOCK_RAW` for maximum control.
* **Predictive Congestion Control:** Pauses transmission *before* packet loss occurs based on AI predictions.
* **Real-Time Feedback Loop:** Latency data is fed back into the model for continuous learning.

## Usage
1.  **Setup Environment:**
    ```bash
    python3 -m venv venv
    source venv/bin/activate
    pip install pandas scikit-learn
    ```
2.  **Run the Stack:**
    ```bash
    sudo ./run_project1.sh
    ```

## Disclaimer
Designed for Linux environments. Requires `sudo` for raw socket access.