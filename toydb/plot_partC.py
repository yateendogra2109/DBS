#!/usr/bin/env python3
"""
plot_partC.py: Generate graphs for Part C - Index Construction Evaluation

This script reads CSV data from test_partC and creates visualization graphs
showing performance comparison between different index construction methods.
"""

import csv
import matplotlib.pyplot as plt
import numpy as np
import os
import sys

def read_csv(filename):
    """Read CSV file and return data as lists"""
    methods = []
    completion_times = []
    pages_accessed = []
    physical_reads = []
    physical_writes = []
    num_records = []
    
    if not os.path.exists(filename):
        print(f"Warning: {filename} not found. Using example data.")
        return None
    
    with open(filename, 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            methods.append(row['Method'])
            completion_times.append(int(row['Completion_Time']))
            pages_accessed.append(int(row['Pages_Accessed']))
            physical_reads.append(int(row['Physical_Reads']))
            physical_writes.append(int(row['Physical_Writes']))
            num_records.append(int(row['Num_Records']))
    
    return {
        'methods': methods,
        'completion_times': completion_times,
        'pages_accessed': pages_accessed,
        'physical_reads': physical_reads,
        'physical_writes': physical_writes,
        'num_records': num_records
    }

def create_index_comparison_graphs(data):
    """Create graphs comparing index construction methods"""
    os.makedirs('graphs', exist_ok=True)
    
    methods = data['methods']
    completion_times = data['completion_times']
    pages_accessed = data['pages_accessed']
    physical_reads = data['physical_reads']
    physical_writes = data['physical_writes']
    
    # Short method names for display
    method_labels = []
    for m in methods:
        if 'Bulk Load' in m and 'Sorted' in m:
            method_labels.append('Bulk Load\n(Sorted)')
        elif 'Bulk Load' in m:
            method_labels.append('Bulk Load')
        elif 'Incremental' in m:
            method_labels.append('Incremental\nInsert')
        else:
            method_labels.append(m)
    
    colors = ['#FF6B6B', '#4ECDC4', '#45B7D1']
    
    # Create figure with subplots
    fig, axes = plt.subplots(2, 2, figsize=(16, 12))
    fig.suptitle('Part C: Index Construction Methods Comparison', 
                 fontsize=18, fontweight='bold')
    
    # Plot 1: Query Completion Time
    ax = axes[0, 0]
    bars1 = ax.bar(method_labels, completion_times, color=colors[:len(methods)], 
                   alpha=0.8, edgecolor='black', linewidth=1.5)
    ax.set_ylabel('Time (seconds)', fontsize=12, fontweight='bold')
    ax.set_title('Query Completion Time', fontsize=14, fontweight='bold')
    ax.grid(True, alpha=0.3, axis='y')
    
    # Add value labels on bars
    for bar in bars1:
        height = bar.get_height()
        ax.text(bar.get_x() + bar.get_width()/2., height,
                f'{int(height)}s',
                ha='center', va='bottom', fontsize=11, fontweight='bold')
    
    # Plot 2: Pages Accessed
    ax = axes[0, 1]
    bars2 = ax.bar(method_labels, pages_accessed, color=colors[:len(methods)], 
                   alpha=0.8, edgecolor='black', linewidth=1.5)
    ax.set_ylabel('Pages Accessed', fontsize=12, fontweight='bold')
    ax.set_title('Number of Pages Accessed', fontsize=14, fontweight='bold')
    ax.grid(True, alpha=0.3, axis='y')
    
    # Add value labels on bars
    for bar in bars2:
        height = bar.get_height()
        ax.text(bar.get_x() + bar.get_width()/2., height,
                f'{int(height)}',
                ha='center', va='bottom', fontsize=10, fontweight='bold')
    
    # Plot 3: Physical Reads
    ax = axes[1, 0]
    bars3 = ax.bar(method_labels, physical_reads, color=colors[:len(methods)], 
                   alpha=0.8, edgecolor='black', linewidth=1.5)
    ax.set_ylabel('Physical Reads', fontsize=12, fontweight='bold')
    ax.set_title('Physical I/O Reads', fontsize=14, fontweight='bold')
    ax.grid(True, alpha=0.3, axis='y')
    
    # Add value labels on bars
    for bar in bars3:
        height = bar.get_height()
        ax.text(bar.get_x() + bar.get_width()/2., height,
                f'{int(height)}',
                ha='center', va='bottom', fontsize=10, fontweight='bold')
    
    # Plot 4: Physical Writes
    ax = axes[1, 1]
    bars4 = ax.bar(method_labels, physical_writes, color=colors[:len(methods)], 
                   alpha=0.8, edgecolor='black', linewidth=1.5)
    ax.set_ylabel('Physical Writes', fontsize=12, fontweight='bold')
    ax.set_title('Physical I/O Writes', fontsize=14, fontweight='bold')
    ax.grid(True, alpha=0.3, axis='y')
    
    # Add value labels on bars
    for bar in bars4:
        height = bar.get_height()
        ax.text(bar.get_x() + bar.get_width()/2., height,
                f'{int(height)}',
                ha='center', va='bottom', fontsize=10, fontweight='bold')
    
    plt.tight_layout()
    filename = 'graphs/partC_index_comparison.png'
    plt.savefig(filename, dpi=300, bbox_inches='tight')
    print(f"Saved: {filename}")
    plt.close()
    
    # Create individual comparison graph (Time vs Pages)
    fig, ax = plt.subplots(figsize=(12, 8))
    
    x = np.arange(len(methods))
    width = 0.35
    
    # Normalize data for better visualization
    time_norm = [t / max(completion_times) * 100 for t in completion_times]
    pages_norm = [p / max(pages_accessed) * 100 for p in pages_accessed]
    
    bars1 = ax.bar(x - width/2, time_norm, width, label='Completion Time (normalized)', 
                   color='#FF6B6B', alpha=0.8)
    bars2 = ax.bar(x + width/2, pages_norm, width, label='Pages Accessed (normalized)', 
                   color='#4ECDC4', alpha=0.8)
    
    ax.set_xlabel('Index Construction Method', fontsize=13, fontweight='bold')
    ax.set_ylabel('Normalized Value (%)', fontsize=13, fontweight='bold')
    ax.set_title('Part C: Normalized Performance Comparison\n(Time and Pages Accessed)', 
                 fontsize=15, fontweight='bold')
    ax.set_xticks(x)
    ax.set_xticklabels(method_labels, fontsize=11)
    ax.legend(fontsize=11)
    ax.grid(True, alpha=0.3, axis='y')
    
    plt.tight_layout()
    filename = 'graphs/partC_normalized_comparison.png'
    plt.savefig(filename, dpi=300, bbox_inches='tight')
    print(f"Saved: {filename}")
    plt.close()
    
    # Print comparison table
    print("\n" + "=" * 90)
    print("Part C: Index Construction Methods Comparison")
    print("=" * 90)
    print(f"{'Method':<25} {'Time (s)':<12} {'Pages':<15} {'Phys Reads':<15} {'Phys Writes':<15}")
    print("-" * 90)
    for i in range(len(methods)):
        print(f"{methods[i]:<25} {completion_times[i]:<12} {pages_accessed[i]:<15} "
              f"{physical_reads[i]:<15} {physical_writes[i]:<15}")
    print("=" * 90)
    print("\nObservations:")
    print("  - Method 3 (Bulk Load Sorted) should be fastest and most efficient")
    print("  - Method 2 (Incremental) may be slowest due to repeated splits")
    print("  - Method 1 (Bulk Load) is intermediate in performance")

def main():
    """Main function"""
    print("=" * 60)
    print("Part C: Generating Index Construction Comparison Graphs")
    print("=" * 60)
    
    # Read CSV file
    csv_file = 'partC_results.csv'
    data = read_csv(csv_file)
    
    if data is None:
        print("Error: Could not read CSV file. Please run test_partC first.")
        sys.exit(1)
    
    # Create graphs
    print("\nGenerating graphs...")
    create_index_comparison_graphs(data)
    
    print("\n" + "=" * 60)
    print("Graph generation complete!")
    print("=" * 60)
    print("\nGraphs saved in 'graphs/' directory:")
    print("  - partC_index_comparison.png (4 subplots)")
    print("  - partC_normalized_comparison.png (normalized comparison)")

if __name__ == '__main__':
    try:
        main()
    except ImportError as e:
        print("Error: Required Python packages not installed.")
        print("Please install matplotlib and numpy:")
        print("  pip install matplotlib numpy")
        sys.exit(1)
    except Exception as e:
        print(f"Error: {e}")
        import traceback
        traceback.print_exc()
        sys.exit(1)

