# gpulite
> Lightweight GPU monitor & benchmark tool for macOS — built in C++
![Platform](https://img.shields.io/badge/platform-macOS-lightgrey)
![Language](https://img.shields.io/badge/language-C%2B%2B17-blue)
![License](https://img.shields.io/badge/license-MIT-green)
![Version](https://img.shields.io/badge/version-0.1.0-orange)

![gpulite](src/images/main.png)
![gpulite](src/images/gpu_status.png)

## Features
- **GPU Status** — Hardware overview: name, vendor, VRAM, Metal support, core count
- **GPU Benchmark** — Metal compute (GFLOPS) and memory-bandwidth (GB/s) tests, with JSON/CSV export
- **GPU Processes** — Processes that actually hold a GPU connection (read from IOKit), with memory and CPU time
- **Live Monitor** — Real GPU utilisation, CPU and memory bars that update in place every second

## Build

```bash
git clone https://github.com/tifelabs/gpulite
cd gpulite
make
./gpulite
```

`make rebuild` does a clean build. Or with CMake:

```bash
cmake -S . -B build && cmake --build build
./build/gpulite
```

> The Metal benchmark is Objective-C++ (`src/gpu/metal_bench.mm`) and the app links
> Metal, IOKit, Foundation and CoreFoundation, so a plain
> `g++ main.cpp src/**/*.cpp` will **not** build it — use `make` or CMake.

## wip
> WIP — balancing this project alongside school

- [x] GPU status (Metal device info)
- [x] GPU benchmark (scored phases)
- [x] GPU process viewer
- [x] Live real-time monitor
- [x] Metal compute benchmark (GFLOPS + GB/s)
- [x] Export results to JSON/CSV
- [ ] Linux support (NVML / ROCm)
- [ ] Windows support

## Requirements
- macOS 10.15+ (uses Metal GPU timestamps)
- Xcode Command Line Tools (`xcode-select --install`)
- CMake 3.16+ (optional, only for the CMake build)

## License
MIT — see [LICENSE](LICENSE).
