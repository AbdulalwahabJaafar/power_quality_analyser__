# Power Quality Waveform Analyser
**UGMFGT-15-1 — Programming for Engineers | UWE 2025–26**

A command-line C program that reads a 3-phase AC power quality log (CSV),
computes key waveform metrics, and produces a structured report.

**GitHub Repository:** [https://github.com/AbdulalwahabJaafar/power_quality_analyser__](https://github.com/AbdulalwahabJaafar/power_quality_analyser__)

---

## File Structure

```
power_analyser/
├── main.c          — Entry point; argument handling and orchestration
├── waveform.c      — All analysis functions (RMS, peak-to-peak, etc.)
├── waveform.h      — WaveformSample struct + function declarations
├── io.c            — CSV loader and results file writer
├── io.h            — I/O function declarations
├── CMakeLists.txt  — CMake build configuration
└── README.md       — This file
```

---

## Build Instructions

### Option 1 — CLion (recommended)
1. Open CLion → **File → Open** → select the `power_analyser/` folder.
2. CLion detects `CMakeLists.txt` automatically.
3. Click the green **Build** button (or press `Ctrl+F9`).
4. The binary is placed in `cmake-build-debug/power_analyser`.

### Option 2 — Command line (gcc)
```bash
gcc -std=c99 -Wall -Wextra main.c waveform.c io.c -o power_analyser -lm
```

### Option 3 — Command line (CMake)
```bash
mkdir build && cd build
cmake ..
cmake --build .
```

---

## Usage
```bash
./power_analyser power_quality_log.csv
```

The program:
1. Prints a full analysis report to the terminal.
2. Writes `results.txt` in the current directory.

### Error cases
| Situation | Behaviour |
|---|---|
| No filename given | Prints usage hint and exits |
| File not found | Prints error to stderr and exits |
| Empty file | Prints error to stderr and exits |

---

## Expected Output (key values)

| Metric | Expected |
|---|---|
| Phase A/B/C RMS | ~229.8 V (COMPLIANT) |
| Peak-to-peak (A) | ~650.0 V |
| DC offset | ~0.00 V |
| Clipped samples per phase | 20 |
| Frequency range | 50.000 – 50.048 Hz |
| Mean power factor | ~0.956 |
| Mean THD | ~2.09% |

---

## Merit / Distinction Extensions Implemented
- **Standard deviation** per phase (population std dev, two-pass algorithm)
- **Bitwise status flags** — each phase health encoded in a `uint8_t`
  - `bit 0` = clipping detected
  - `bit 1` = RMS out of EN 50160 tolerance

---

## Dependencies
- C99 compiler (gcc / clang)
- CMake 3.15+
- Standard C library + math library (`-lm`)
