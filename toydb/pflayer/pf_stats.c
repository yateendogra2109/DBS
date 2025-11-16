/* pf_stats.c: Statistics tracking for PF layer */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pf.h"
#include "pftypes.h"

/* Statistics structure */
typedef struct PF_Stats {
    long pages_accessed;      /* Total pages accessed (read/write) */
    long logical_reads;       /* Logical I/O count (buffer hits) */
    long logical_writes;      /* Logical write count */
    long physical_reads;      /* Physical I/O count (disk reads) */
    long physical_writes;     /* Physical I/O count (disk writes) */
    long buffer_hits;         /* Buffer cache hits */
    long buffer_misses;       /* Buffer cache misses */
} PF_Stats;

static PF_Stats PF_stats = {0, 0, 0, 0, 0, 0, 0};

/* Get statistics */
void PF_GetStats(PF_Stats *stats)
{
    if (stats != NULL)
        *stats = PF_stats;
}

/* Reset statistics */
void PF_ResetStats()
{
    memset(&PF_stats, 0, sizeof(PF_Stats));
}

/* Print statistics */
void PF_PrintStats()
{
    printf("\n=== Buffer Statistics ===\n");
    printf("Pages Accessed (Read/Write): %ld\n", PF_stats.pages_accessed);
    printf("Logical Reads: %ld\n", PF_stats.logical_reads);
    printf("Logical Writes: %ld\n", PF_stats.logical_writes);
    printf("Physical Reads: %ld\n", PF_stats.physical_reads);
    printf("Physical Writes: %ld\n", PF_stats.physical_writes);
    printf("Buffer Hits: %ld\n", PF_stats.buffer_hits);
    printf("Buffer Misses: %ld\n", PF_stats.buffer_misses);
    if (PF_stats.buffer_hits + PF_stats.buffer_misses > 0) {
        double hit_ratio = (double)PF_stats.buffer_hits / 
                          (PF_stats.buffer_hits + PF_stats.buffer_misses) * 100.0;
        printf("Hit Ratio: %.2f%%\n", hit_ratio);
    }
    printf("========================\n\n");
}

/* Increment physical reads */
void PF_IncPhysicalReads()
{
    PF_stats.physical_reads++;
    PF_stats.pages_accessed++;
}

/* Increment physical writes */
void PF_IncPhysicalWrites()
{
    PF_stats.physical_writes++;
    PF_stats.pages_accessed++;
}

/* Increment logical reads */
void PF_IncLogicalReads()
{
    PF_stats.logical_reads++;
    PF_stats.pages_accessed++;
    PF_stats.buffer_hits++;
}

/* Increment logical writes */
void PF_IncLogicalWrites()
{
    PF_stats.logical_writes++;
    PF_stats.pages_accessed++;
}

/* Increment buffer misses */
void PF_IncBufferMisses()
{
    PF_stats.buffer_misses++;
    PF_stats.pages_accessed++;
}

/* Increment buffer hits */
void PF_IncBufferHits()
{
    PF_stats.buffer_hits++;
}

