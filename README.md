# Advanced Adaptive Optics: EKF Wavefront Estimation & Phase Correction

A C++/SFML simulation and MATLAB validation suite that uses an Extended Kalman Filter (EKF) to estimate distorted wavefronts on a 20×20 grid and test opposing phase correction.

## Why I Built This
After building my first adaptive optics simulation (`adaptive-optics-simulation`) to model corneal rebound decay, I wanted to go a step further into how a real system would actually *estimate* distorted light when sensor measurements are noisy and nonlinear. This project is my sandbox for learning how Kalman filtering works with wave-phase math, visualizing what happens on a 2D pupil grid, and double-checking my C++ logic in MATLAB.

**Scope note:** Just like my first project, this is a software simulation built to learn optical math, signal estimation, and C++/MATLAB—not a physical ray-tracer or hardware prototype. Real adaptive optics hardware requires physical wavefront sensors, actuators, and optical bench calibration that go far beyond a Chromebook simulation.

## What's Inside
- **`/cpp`:** Interactive C++17 and SFML visualizer showing a 20×20 pupil heatmap (`vmin = -7.0` to `vmax = 7.0`), live sliders, and EKF update readouts.
- **`/matlab`:** Validation scripts (`run_ekf_validation.m`) and wavefront data (`baseline_matrix.csv`, `astigmatism_matrix.csv`) used to test and verify the nonlinear EKF math offline.

## How the Simulation Works
- **Wavefront Heatmap:** Each cell inside the circular pupil mask (`dx^2 + dy^2 <= rad^2`) is colored based on its local phase/wavefront distortion value—warmer/brighter vs. cooler/darker colors show the strength and direction of the error. Cells outside the pupil mask stay dark.
- **Stepping the Filter (`C` key):** Pressing **`C`** runs one EKF update step across the 20×20 grid:
  1. **Predicts uncertainty:** Adds process noise (`q_val = 0.02`) to the error covariance matrix.
  2. **Simulates a noisy measurement:** Wraps the true wavefront (scaled by the prescription slider `rxSlider`) through a nonlinear sine model with Gaussian noise controlled by the dB slider (`db / 50.0`).
  3. **Updates the estimate:** Uses the sine model's derivative (`cos(x_now)`) as the Jacobian to compute the Kalman gain and update the wavefront estimate and covariance.
  4. **Updates readouts:** Scales down `noise_mult` (`*= 0.65`), refreshes the average Kalman gain (`K`), measurement noise (`R`), and noise sliders, and logs the step in the terminal.
- **LC Correction:** Represents the opposing wavefront/phase compensation (`-est_w`) applied against the estimated wavefront error (`est_w`). Adding the correction back to the actual wavefront (`actual_w + opp_corr`) shows how much distortion is canceled out and brings the post-correction residual (`avg_res`) closer to zero.

## Build and Run
- **Languages:** C++17 (SFML) and MATLAB
- **Environment:** Linux (Crostini) on a Chromebook

### C++ / SFML Visualizer
Run the build script (or compile manually) from `/cpp` to build `src/main.cpp` into `./build/engine`:
```bash
mkdir -p build
g++ src/main.cpp -o build/engine -lsfml-graphics -lsfml-window -lsfml-system
./build/engine
