#!/bin/bash
# generate_all_graphs.sh: Generate all graphs for the assignment

echo "=========================================="
echo "Generating All Graphs for DBS Assignment"
echo "=========================================="
echo ""

# Check if Python is available
if ! command -v python3 &> /dev/null; then
    echo "Error: python3 not found. Please install Python 3."
    exit 1
fi

# Check if required packages are installed
echo "Checking Python packages..."
python3 -c "import matplotlib; import numpy" 2>/dev/null
if [ $? -ne 0 ]; then
    echo "Error: Required Python packages not installed."
    echo "Please install them with: pip install matplotlib numpy"
    exit 1
fi

echo "Python packages OK!"
echo ""

# Create graphs directory
mkdir -p graphs

# Generate Part A graphs
echo "Generating Part A graphs..."
if [ -f "partA_lru_results.csv" ] || [ -f "partA_mru_results.csv" ]; then
    python3 plot_partA.py
    echo ""
else
    echo "Warning: Part A CSV files not found. Run test_partA first."
    echo ""
fi

# Generate Part B graphs
echo "Generating Part B graphs..."
python3 plot_partB.py
echo ""

# Generate Part C graphs
echo "Generating Part C graphs..."
python3 plot_partC.py
echo ""

echo "=========================================="
echo "All graphs generated successfully!"
echo "=========================================="
echo "Graphs are saved in the 'graphs/' directory."
echo ""
ls -lh graphs/*.png 2>/dev/null | awk '{print $9, "(" $5 ")"}'

