/* pf_stats.h: Statistics tracking header */
#ifndef PF_STATS_H
#define PF_STATS_H

typedef struct PF_Stats {
    long pages_accessed;
    long logical_reads;
    long logical_writes;
    long physical_reads;
    long physical_writes;
    long buffer_hits;
    long buffer_misses;
} PF_Stats;

extern void PF_GetStats(PF_Stats *stats);
extern void PF_ResetStats();
extern void PF_PrintStats();
extern void PF_IncPhysicalReads();
extern void PF_IncPhysicalWrites();
extern void PF_IncLogicalReads();
extern void PF_IncLogicalWrites();
extern void PF_IncBufferMisses();
extern void PF_IncBufferHits();

#endif /* PF_STATS_H */

