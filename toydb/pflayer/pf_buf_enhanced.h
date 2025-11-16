/* pf_buf_enhanced.h: Enhanced buffer management with LRU/MRU and statistics */
#ifndef PF_BUF_ENHANCED_H
#define PF_BUF_ENHANCED_H

#include "pf.h"
#include "pftypes.h"

/* Replacement strategies */
#define PF_REPLACE_LRU 0
#define PF_REPLACE_MRU 1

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

/* Enhanced buffer initialization */
extern void PF_InitEnhanced(int buffer_pool_size, int replace_strategy);
extern void PF_GetStats(PF_Stats *stats);
extern void PF_ResetStats();
extern void PF_PrintStats();

/* Enhanced file open with replacement strategy */
extern int PF_OpenFileWithStrategy(char *fname, int replace_strategy);

#endif /* PF_BUF_ENHANCED_H */

