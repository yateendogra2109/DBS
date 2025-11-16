# DBS Assignment Implementation

This implementation covers three parts of the database assignment:
- **Part A**: Page buffering with LRU/MRU replacement strategies and statistics
- **Part B**: Slotted-page structure for variable-length records
- **Part C**: Index construction evaluation (bulk load vs incremental)

## Files Added/Modified

### New Files (in toydb folder):
- `pflayer/pf_stats.h` and `pflayer/pf_stats.c`: Statistics tracking for buffer management
- `slotted_page.h` and `slotted_page.c`: Slotted-page structure implementation
- `test_partA.c`: Test program for Part A
- `test_partB.c`: Test program for Part B
- `test_partC.c`: Test program for Part C
- `Makefile`: Build configuration for all parts
- `README.md`: This file

### Modified Files (minimal changes):
- `pflayer/buf.c`: Added statistics tracking hooks (wrapped in `#ifdef PF_STATS_ENABLED`)

## Compilation

### Prerequisites
- C compiler (cc/gcc)
- Make utility
- Standard C libraries

### Build Instructions

1. **Compile all parts:**
   ```bash
   cd toydb
   make all
   ```

2. **Compile individual parts:**
   ```bash
   make test_partA    # Part A: Buffer management
   make test_partB    # Part B: Slotted-page
   make test_partC    # Part C: Index evaluation
   ```

3. **Clean build artifacts:**
   ```bash
   make clean
   ```

## Running the Tests

### Part A: Page Buffering with Statistics

Tests different read/write query mixtures and generates CSV files for graph plotting.

```bash
./test_partA
```

**Output:**
- `partA_lru_results.csv`: Results for LRU strategy
- `partA_mru_results.csv`: Results for MRU strategy

**Graph Plotting:**
- X-axis: Read/Write mixture percentages (100% read, 90% read/10% write, ..., 50% read/50% write)
- Y-axis: Statistics (pages accessed, logical/physical I/O counts, buffer hits/misses)

### Part B: Slotted-Page Structure

Tests slotted-page structure with student data and compares with static record management.

```bash
./test_partB [student_file]
```

Default student file: `data1/student.txt`

**Output:**
- Space utilization statistics
- Comparison table showing static vs slotted-page management for different max record lengths

### Part C: Index Construction Evaluation

Compares three methods of index construction:
1. Bulk load from existing file
2. Incremental insert
3. Bulk load with pre-sorted data

```bash
./test_partC [student_file]
```

Default student file: `data1/student.txt`

**Output:**
- Performance metrics (time, pages accessed) for each method
- Comparison of query completion time and page access counts

## Implementation Details

### Part A: Buffer Management

- **Statistics Tracking**: Added hooks in `buf.c` to track:
  - Pages accessed (read/write)
  - Logical I/O (buffer hits)
  - Physical I/O (disk reads/writes)
  - Buffer hit/miss ratios

- **Replacement Strategies**:
  - **LRU (Least Recently Used)**: Current implementation uses tail-to-head search (default behavior)
  - **MRU (Most Recently Used)**: Would use head-to-tail search (requires additional implementation)

- **Configurable Buffer Pool**: Framework added via `PF_SetBufferPoolSize()` (requires integration)

### Part B: Slotted-Page Structure

- **Variable-Length Records**: Supports records of different sizes
- **Page Layout**:
  - Header: num_slots, free_space_offset, slot_array_offset
  - Slot array: Grows from start of data area
  - Record data: Grows from end of data area
- **Operations**:
  - Insert: Finds page with space or allocates new page
  - Delete: Marks slot as free
  - Get: Retrieves record by ID
  - Sequential scan: Iterates through all records

### Part C: Index Construction

- **Method 1**: Bulk load from existing file
- **Method 2**: Incremental insert (one record at a time)
- **Method 3**: Bulk load with pre-sorted data (optimized for sorted input)

## Testing with student.txt

The test programs are designed to work with the provided `student.txt` file:

```bash
# Part A
./test_partA

# Part B
./test_partB data1/student.txt

# Part C
./test_partC data1/student.txt
```

## Generating Graphs

After running the tests, you can generate visualization graphs:

### Part A Graphs

```bash
# Generate graphs from CSV files
python3 plot_partA.py
```

This creates graphs in the `graphs/` directory showing:
- Pages accessed vs read/write mixture
- Logical/physical I/O counts
- Buffer hits/misses
- Hit ratio comparison (LRU vs MRU)

### Part B Visualization

```bash
# Generate comparison table visualization
python3 plot_partB.py
```

### Part C Visualization

```bash
# Generate index construction comparison
python3 plot_partC.py
```

### Generate All Graphs

```bash
# Generate all graphs at once
chmod +x generate_all_graphs.sh
./generate_all_graphs.sh
```

**Note:** You need to install Python packages first:
```bash
pip install matplotlib numpy
```

## Notes

1. **Statistics**: Enable statistics tracking by compiling with `-DPF_STATS_ENABLED` flag (included in Makefile)

2. **Buffer Pool Size**: Currently uses default `PF_MAX_BUFS` (20). To make it configurable, additional modifications to `buf.c` would be needed.

3. **Replacement Strategy**: The current buffer manager uses a simple LRU-like approach. Full MRU support would require additional tracking of access patterns.

4. **Error Handling**: All error codes follow the PF layer error conventions. Check return values and use `PF_PrintError()` for diagnostics.

## Troubleshooting

1. **Compilation errors**: Ensure you're in the `toydb` directory and all subdirectories (`pflayer`, `amlayer`) are present.

2. **Missing student.txt**: Use the provided data file or specify path as command-line argument.

3. **Permission errors**: Ensure write permissions in the current directory for output files.

4. **Link errors**: Make sure `pflayer.o` and `amlayer.o` are built first:
   ```bash
   cd pflayer && make pflayer.o
   cd ../amlayer && make amlayer.o
   ```

## Results Interpretation

### Part A Graphs
- Plot X-axis as read/write mixture (0% write to 50% write)
- Plot Y-axis as each statistic (pages accessed, logical I/O, physical I/O)
- Compare LRU vs MRU performance

### Part B Table
- Compare space utilization between static and slotted-page management
- Static management assumes fixed record length (wastes space)
- Slotted-page adapts to variable lengths (better utilization)

### Part C Comparison
- Method 3 (bulk load sorted) should be fastest
- Method 2 (incremental) may be slowest due to repeated splits
- Method 1 (bulk load) is intermediate

## Author Notes

This implementation minimizes changes to existing code by:
- Using conditional compilation (`#ifdef`) for statistics
- Creating wrapper functions where possible
- Adding new files instead of modifying existing ones extensively

The code follows the original coding style and maintains backward compatibility with existing test programs.

