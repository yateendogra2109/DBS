#!/usr/bin/env python3
"""
plot_partB.py: Generate table visualization for Part B - Slotted-page Structure

This script can be used to visualize the comparison table between
static and slotted-page record management.
"""

import matplotlib.pyplot as plt
import numpy as np
import sys

def create_comparison_table():
    """
    Create a visualization table comparing static vs slotted-page management.
    This is a template - actual data should come from test_partB output.
    """
    # Example data structure (replace with actual data from test output)
    max_record_lengths = [100, 200, 300, 400, 500]
    static_pages = [50, 100, 150, 200, 250]  # Example values
    slotted_pages = [45, 90, 135, 180, 225]  # Example values
    static_utilization = [80.0, 75.0, 70.0, 65.0, 60.0]  # Example percentages
    slotted_utilization = [88.0, 85.0, 82.0, 78.0, 75.0]  # Example percentages
    
    # Create figure
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(14, 6))
    
    # Plot 1: Pages comparison
    x = np.arange(len(max_record_lengths))
    width = 0.35
    
    ax1.bar(x - width/2, static_pages, width, label='Static Management', color='lightcoral', alpha=0.8)
    ax1.bar(x + width/2, slotted_pages, width, label='Slotted-Page', color='lightblue', alpha=0.8)
    
    ax1.set_xlabel('Max Record Length (bytes)', fontsize=11, fontweight='bold')
    ax1.set_ylabel('Number of Pages', fontsize=11, fontweight='bold')
    ax1.set_title('Part B: Pages Required Comparison', fontsize=13, fontweight='bold')
    ax1.set_xticks(x)
    ax1.set_xticklabels(max_record_lengths)
    ax1.legend(fontsize=10)
    ax1.grid(True, alpha=0.3, axis='y')
    
    # Plot 2: Utilization comparison
    ax2.plot(max_record_lengths, static_utilization, 'o-', label='Static Management', 
             linewidth=2, markersize=8, color='red')
    ax2.plot(max_record_lengths, slotted_utilization, 's-', label='Slotted-Page', 
             linewidth=2, markersize=8, color='blue')
    
    ax2.set_xlabel('Max Record Length (bytes)', fontsize=11, fontweight='bold')
    ax2.set_ylabel('Space Utilization (%)', fontsize=11, fontweight='bold')
    ax2.set_title('Part B: Space Utilization Comparison', fontsize=13, fontweight='bold')
    ax2.legend(fontsize=10)
    ax2.grid(True, alpha=0.3)
    ax2.set_ylim(0, 100)
    
    plt.tight_layout()
    plt.savefig('graphs/partB_comparison.png', dpi=300, bbox_inches='tight')
    print("Saved: graphs/partB_comparison.png")
    plt.close()
    
    # Create text table
    print("\n" + "=" * 80)
    print("Part B: Static vs Slotted-Page Management Comparison")
    print("=" * 80)
    print(f"{'Max Record Length':<20} {'Static Pages':<15} {'Slotted Pages':<15} "
          f"{'Static Util %':<15} {'Slotted Util %':<15}")
    print("-" * 80)
    for i, mrl in enumerate(max_record_lengths):
        print(f"{mrl:<20} {static_pages[i]:<15} {slotted_pages[i]:<15} "
              f"{static_utilization[i]:<15.2f} {slotted_utilization[i]:<15.2f}")
    print("=" * 80)

def main():
    """Main function"""
    print("=" * 60)
    print("Part B: Generating Comparison Visualization")
    print("=" * 60)
    print("\nNote: This script uses example data.")
    print("For actual results, parse the output from test_partB.")
    print()
    
    import os
    os.makedirs('graphs', exist_ok=True)
    
    create_comparison_table()
    
    print("\nGraph saved in 'graphs/partB_comparison.png'")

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

