# CFG and Dominator Analysis Tool

A command-line tool for analyzing LLVM IR files to compute Control Flow Graphs (CFG), Dominator Sets, Dominator Trees, and Post-Dominators.

## Features

- **Control Flow Graph (CFG)**: Constructs and prints the control flow graph for each function
- **Dominator Sets**: Computes and displays the set of dominators for each basic block
- **Dominator Tree**: Computes immediate dominators to create the dominator tree
- **Post-Dominators**: Computes and displays post-dominator sets
- **Graphviz Export**: Generates DOT files and PNG images for visualization

## Prerequisites

- LLVM (tested with LLVM 21)
- CMake (3.20+)
- C++17 compatible compiler
- Graphviz (optional, for generating graph images)

### Installing Dependencies

**Ubuntu/Debian:**

```bash
sudo apt update
sudo apt install llvm llvm-dev clang cmake graphviz
```

**Fedora:**

```bash
sudo dnf install llvm llvm-devel clang cmake graphviz
```

## Building

### Using the build script:

```bash
chmod +x build.sh
./build.sh
```

### Manual build:

```bash
mkdir -p build && cd build
cmake ..
make -j$(nproc)
```

The executable will be created at `build/bin/cfg-dom-analyzer`.

## Usage

### Basic Usage

```bash
./build/bin/cfg-dom-analyzer <input.ll> [options]
```

### Options

| Option             | Description                                    |
| ------------------ | ---------------------------------------------- |
| `-o <file>`        | Output file for text results (default: stdout) |
| `-task=<task>`     | Analysis task to perform (see below)           |
| `-function=<name>` | Analyze only the specified function            |
| `-graphs`          | Generate Graphviz DOT files and PNG images     |
| `-graph-dir=<dir>` | Directory for graph output (default: ./graphs) |
| `-v`               | Verbose output                                 |
| `-help`            | Show help message                              |

### Available Tasks

| Task      | Description                           |
| --------- | ------------------------------------- |
| `all`     | Perform all analyses (default)        |
| `cfg`     | Control Flow Graph only               |
| `dom`     | Dominator sets only                   |
| `domtree` | Dominator tree (immediate dominators) |
| `postdom` | Post-dominators only                  |

### Examples

**Analyze all functions with all analyses:**

```bash
./build/bin/cfg-dom-analyzer input.ll -task=all
```

**Generate CFG and save to file:**

```bash
./build/bin/cfg-dom-analyzer input.ll -task=cfg -o output.txt
```

**Analyze specific function with graphs:**

```bash
./build/bin/cfg-dom-analyzer input.ll -function=main -task=domtree -graphs
```

**Full analysis with graph generation:**

```bash
./build/bin/cfg-dom-analyzer input.ll -task=all -o results.txt -graphs -graph-dir=./my_graphs
```

## Generating LLVM IR from C/C++ Files

Before using this tool, you need to generate LLVM IR from your source files:

```bash
# For C files
clang -S -emit-llvm -O0 -fno-discard-value-names input.c -o input.ll

# For C++ files
clang++ -S -emit-llvm -O0 -fno-discard-value-names input.cpp -o input.ll
```

The `-fno-discard-value-names` flag preserves variable and block names for better readability.

## Running Tests

```bash
chmod +x run_tests.sh
./run_tests.sh
```

This will:

1. Generate LLVM IR for all test files in `tests/`
2. Run the analyzer on each IR file
3. Save results to `output/`
4. Generate Graphviz visualizations in `output/graphs/`

## Output Format

### CFG Output

```
=== Control Flow Graph for function: main ===

Basic Blocks: 4

Block: entry
  Predecessors: (none - entry block)
  Successors: if.then, if.else

Block: if.then
  Predecessors: entry
  Successors: if.end
...
```

### Dominator Sets Output

```
=== Dominator Sets ===

Dom(entry) = { entry }
Dom(if.then) = { entry, if.then }
Dom(if.else) = { entry, if.else }
Dom(if.end) = { entry, if.end }
```

### Dominator Tree Output

```
=== Dominator Tree ===

entry
  if.then
  if.else
  if.end
```

### Post-Dominator Sets Output

```
=== Post-Dominator Sets ===

PostDom(entry) = { entry, if.end }
PostDom(if.then) = { if.then, if.end }
PostDom(if.else) = { if.else, if.end }
PostDom(if.end) = { if.end }
```

## Project Structure

```
.
├── CMakeLists.txt          # Build configuration
├── build.sh                # Build script
├── run_tests.sh            # Test runner script
├── README.md               # This file
├── src/
│   ├── main.cpp            # CLI entry point
│   ├── CFGBuilder.h        # CFG construction header
│   ├── CFGBuilder.cpp      # CFG construction implementation
│   ├── DominatorAnalysis.h # Dominator analysis header
│   ├── DominatorAnalysis.cpp # Dominator analysis implementation
│   ├── GraphvizExporter.h  # Graphviz export header
│   └── GraphvizExporter.cpp # Graphviz export implementation
├── tests/
│   ├── if-else.c           # Simple if-else test
│   ├── loop-test.c         # Loop constructs test
│   ├── switch-test.c       # Switch statement test
│   └── nested-loops.c      # Nested loops test
└── output/<file-name>      # Generated output (after running tests)
    ├── name_analysis.txt   # Textual analysis results
    ├── name.ll             # LLVM IR file
    └── graphs/             # Graphviz DOT and PNG files
```

## Algorithm Overview

### Dominator Computation (Iterative Dataflow)

Initialization:

$$
\operatorname{Dom}(\text{entry}) = \{\text{entry}\}
$$

$$
\operatorname{Dom}(b) = \text{AllBlocks}, \quad \forall b \ne \text{entry}
$$

Iterative step (until fixed point):

$$
\operatorname{Dom}(b)
=
\{b\}
\;\cup\;
\bigcap_{p \in \operatorname{Pred}(b)}
\operatorname{Dom}(p)
$$

### Immediate Dominator Computation

For each block \( B \ne \text{entry} \):

1. Define the set of strict dominators:

$$
S = \operatorname{Dom}(B) \setminus \{B\}
$$

2. The immediate dominator of \( B \), denoted \( \operatorname{IDom}(B) \), is the unique block \( D \in S \) such that:

$$
\forall D' \in S,\; D' \ne D \Rightarrow D' \notin \operatorname{Dom}(D)
$$

Equivalently,

$$
\operatorname{IDom}(B)
=
\text{the unique strict dominator of } B
\text{ not dominated by any other strict dominator.}
$$

### Post-Dominator Computation

Initialization:

$$
\operatorname{PostDom}(\text{exit}) = \{\text{exit}\}
$$

$$
\operatorname{PostDom}(b) = \text{AllBlocks}, \quad \forall b \ne \text{exit}
$$

Iterative step (until fixed point):

$$
\operatorname{PostDom}(b)
=
\{b\}
\;\cup\;
\bigcap_{s \in \operatorname{Succ}(b)}
\operatorname{PostDom}(s)
$$

## References

- Aho, A. V., Lam, M. S., Sethi, R., & Ullman, J. D. (2006). Compilers: Principles, Techniques, and Tools
- Cooper, K. D., & Torczon, L. (2011). Engineering a Compiler
- LLVM Documentation: https://llvm.org/docs/
