# Art Gallery Triangulation and Guard Placement

**Course:** CS218
**Authors:** Kamalkorak Adhikari (24B0998) & Abhinav V (24B1007)

## Problem Statement

This project implements an algorithm to solve the **Art Gallery Problem** for a polygonal region $P$ with $h$ holes. Given an outer polygon and $h$ simple non-intersecting polygonal holes, the goal is to:
1. Triangulate the polygonal region containing holes.
2. Output a set of strategically placed guards such that every point inside the gallery is visible. The number of guards is strictly upper-bounded by $\lfloor(n + 2h)/3\rfloor$, where $n$ is the total number of original vertices.

## Architecture and Approach

The implementation leverages the standard **triangulate-and-3-color strategy**, designed in two robust layers:

### 1. Fast Path (Expected $O(N \log N)$)
* **Hole Merging**: An $O(N \log N)$ horizontal plane-sweep algorithm discovers mutually visible vertices (bridges) between holes and the outer boundary to merge the input into a single weakly simple polygon. Splicing operations utilize an $O(1)$ cyclic linked-list structure.
* **Monotone Partitioning**: Employs a vertical sweep-line approach alongside Doubly-Connected Edge Lists (DCEL) to partition the weakly simple polygon into $y$-monotone pieces in $O(N \log N)$ time.
* **Linear Triangulation**: Each monotone face is triangulated via a classic $O(N)$ stack-based algorithm.
* **Guard Placement**: Calculates a 3-coloring of the triangulation's dual graph using BFS, dynamically picking the smallest color class subset for each connected component.

### 2. Fallback Path
If mathematical fast-path validations fail (e.g., due to harsh floating-point limitations or unresolvable degenerate configurations), the system falls back on:
* Validated edge-intersection tests for robust bridge discovery.
* $O(N^2)$ Ear-Clipping for resilient and correct final triangulation.

## Requirements

* **Compiler**: C++20 standard supported compiler (`g++`)
* **Build System**: `make`
* **Plotting**: Python 3 and standard scientific modules (`matplotlib`) for visualizing results.
* **Environment**: Tested on WSL / Linux and Windows (PowerShell/CMD).

## Build Instructions

Compile the `gallery_guard` executable using the provided Makefile:

```bash
make
```

## Running the Tests

A helper shell script `test.sh` is provided to compile, execute, and generate visualization plots effortlessly.

### Run All Default Tests
Running the script without arguments will process all input files defined in the `tests/` directory:
```bash
./test.sh
```
Results, including the output vertex lists and generated `matplotlib` plots (stars denoting the guards), will be automatically output into the `out/` and `plots/` directories.

### Run a Custom Test
You can pass custom input and output targets:
```bash
./test.sh path/to/input.txt path/to/output.txt
```
Plots are automatically stored as `.png` files in the current working directory mimicking the output text file name.

## Code Structure

* **`source/main.cpp`**: I/O entry point.
* **`source/geometry.cpp`**: Vector logic, winding tests, and primitives.
* **`source/dcel.cpp`**: Doubly-Connected Edge List components.
* **`source/sweepline.cpp`**: The primary $O(N \log N)$ active sweep-line structure and helper state algorithms.
* **`source/triangulation.cpp`**: Hole-merging logic, fallbacks, and integration bridging.
* **`source/guards.cpp`**: Dual graph BFS building and coloring.
