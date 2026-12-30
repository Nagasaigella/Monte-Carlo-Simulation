# Monte-Carlo-Simulation

A multi-threaded C++20 Monte Carlo simulation estimating $\pi$ with zero hot-loop heap allocations, per-worker deterministic seeding (`std::seed_seq`), cache-line-aligned worker accumulators (`alignas(64)`), and parallel Welford moment merging.

## Build & Run

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/mc_pi
```

For native CPU tuning on local benchmarks:

```bash
g++ -std=c++20 -O3 -march=native -pthread src/main.cpp -o mc_pi
./mc_pi
```
