#!/bin/bash

# Test script for CFG and Dominator Analysis Tool
# This script generates LLVM IR from test files and runs the analyzer

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"
TESTS_DIR="$SCRIPT_DIR/tests"
OUTPUT_DIR="$SCRIPT_DIR/output"
ANALYZER="$BUILD_DIR/bin/cfg-dom-analyzer"
COMPILER_OPTIMIZATION="O0"

# Check if analyzer is built
if [ ! -f "$ANALYZER" ]; then
    echo "Error: Analyzer not found. Run ./build.sh first."
    exit 1
fi

rm -r "$OUTPUT_DIR"

# Create output directory
mkdir -p "$OUTPUT_DIR"

echo "=========================================="
echo "CFG and Dominator Analysis Test Suite"
echo "=========================================="
echo ""

# Process each test file
for testfile in "$TESTS_DIR"/*.c "$TESTS_DIR"/*.cpp; do
    if [ ! -f "$testfile" ]; then
        continue
    fi
    
    basename=$(basename "$testfile")
    name="${basename%.*}"
    ext="${basename##*.}"
    
    echo "Processing: $basename"
    echo "-------------------------------------------"
    
    # mkdir -p "$OUTPUT_DIR/$name/ir"
    mkdir -p "$OUTPUT_DIR/$name/graphs"

    # Generate LLVM IR
    irfile="$OUTPUT_DIR/$name/${name}.ll"
    
    if [ "$ext" = "cpp" ]; then
        clang++ -S -emit-llvm -$COMPILER_OPTIMIZATION -fno-discard-value-names "$testfile" -o "$irfile"
    else
        clang -S -emit-llvm -$COMPILER_OPTIMIZATION -fno-discard-value-names "$testfile" -o "$irfile"
    fi
    
    echo "  Generated IR: $irfile"
    
    # Run analyzer with all analyses
    outputfile="$OUTPUT_DIR/$name/${name}_analysis.txt"
    "$ANALYZER" "$irfile" -task=all -o "$outputfile" -graph-dir="$OUTPUT_DIR/$name/graphs" -graphs
    
    echo "  Analysis output: $outputfile"
    echo "  Graphs directory: $OUTPUT_DIR/$name/graphs/"
    echo ""
done

echo "=========================================="
echo "All tests completed!"
echo "=========================================="
echo ""
echo "Output files are in: $OUTPUT_DIR/"
echo ""
echo "To view analysis results:"
echo "  cat $OUTPUT_DIR/<name>_analysis.txt"
echo ""
echo "To view graphs (if Graphviz is installed):"
echo "  xdg-open $OUTPUT_DIR/<name>/graphs/<name>.png"
