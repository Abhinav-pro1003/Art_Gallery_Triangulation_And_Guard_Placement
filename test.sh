#!/bin/bash

echo "Compiling project..."
make

if [ $? -eq 0 ]; then
    if [ $# -gt 0 ]; then
        INPUT_FILE=$1
        if [ -f "$INPUT_FILE" ]; then
            if [ $# -ge 2 ]; then
                OUTPUT_FILE=$2
                echo "Running on input file: $INPUT_FILE, storing output in: $OUTPUT_FILE"
                ./gallery_guard.exe < "$INPUT_FILE" > "$OUTPUT_FILE"
                python3 plot.py "$INPUT_FILE" "$OUTPUT_FILE"
            else
                echo "Running on input file: $INPUT_FILE"
                ./gallery_guard.exe < "$INPUT_FILE" > "output.txt"
                python3 plot.py "$INPUT_FILE"
            fi
        else
            echo "Error: File '$INPUT_FILE' not found."
            exit 1
        fi
    else
        echo "Compilation successful! Running all tests and generating plots..."
        python3 plot.py --all
        echo "Done! Check the 'out/' and 'plots/' directories for results."
    fi
else
    echo "Compilation failed!"
    exit 1
fi
