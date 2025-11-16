/* pf_buf_enhanced.c: Enhanced buffer management with LRU/MRU replacement */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "pf.h"
#include "pftypes.h"
#include "pf_buf_enhanced.h"

/* Global variables for enhanced buffer management */
static int PF_buffer_pool_size = PF_MAX_BUFS;
static int PF_replace_strategy = PF_REPLACE_LRU;
static PF_Stats PF_stats = {0, 0, 0, 0, 0, 0, 0};

/* Track access time for LRU/MRU */
static long *PF_access_time = NULL;
static long PF_time_counter = 0;

/* Initialize enhanced buffer management */
void PF_InitEnhanced(int buffer_pool_size, int replace_strategy)
{
    PF_buffer_pool_size = buffer_pool_size;
    PF_replace_strategy = replace_strategy;
    PF_ResetStats();
    
    /* Allocate access time array */
    if (PF_access_time != NULL)
        free(PF_access_time);
    PF_access_time = (long *)malloc(buffer_pool_size * sizeof(long));
    if (PF_access_time == NULL) {
        fprintf(stderr, "Error: Cannot allocate access time array\n");
        exit(1);
    }
    
    /* Initialize access times */
    int i;
    for (i = 0; i < buffer_pool_size; i++)
        PF_access_time[i] = 0;
    
    PF_time_counter = 0;
}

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

/* Enhanced buffer get with statistics and replacement strategy */
int PFbufGetEnhanced(int fd, int pagenum, PFfpage **fpage, 
                     int (*readfcn)(), int (*writefcn)(), int replace_strategy)
{
    PFbpage *bpage;
    int error;
    static int buffer_index = 0;
    
    /* Update time counter */
    PF_time_counter++;
    
    /* Check if page is in buffer */
    if ((bpage = PFhashFind(fd, pagenum)) == NULL) {
        /* Page not in buffer - MISS */
        PF_stats.buffer_misses++;
        PF_stats.pages_accessed++;
        
        /* Allocate buffer page */
        if ((error = PFbufInternalAllocEnhanced(&bpage, writefcn, replace_strategy)) != PFE_OK) {
            *fpage = NULL;
            return error;
        }
        
        /* Read the page from disk - PHYSICAL READ */
        PF_stats.physical_reads++;
        if ((error = (*readfcn)(fd, pagenum, &bpage->fpage)) != PFE_OK) {
            PFbufUnlink(bpage);
            PFbufInsertFree(bpage);
            *fpage = NULL;
            return error;
        }
        
        /* Insert into hash table */
        if ((error = PFhashInsert(fd, pagenum, bpage)) != PFE_OK) {
            PFbufUnlink(bpage);
            PFbufInsertFree(bpage);
            return error;
        }
        
        /* Set fields */
        bpage->fd = fd;
        bpage->page = pagenum;
        bpage->dirty = FALSE;
        
        /* Update access time for this buffer slot */
        if (PF_access_time != NULL && buffer_index < PF_buffer_pool_size) {
            PF_access_time[buffer_index] = PF_time_counter;
            buffer_index = (buffer_index + 1) % PF_buffer_pool_size;
        }
    }
    else if (bpage->fixed) {
        /* Page already fixed - return error but set pointer */
        *fpage = &bpage->fpage;
        PFerrno = PFE_PAGEFIXED;
        return PFerrno;
    }
    else {
        /* Page in buffer - HIT */
        PF_stats.buffer_hits++;
        PF_stats.logical_reads++;
        PF_stats.pages_accessed++;
    }
    
    /* Fix the page */
    bpage->fixed = TRUE;
    *fpage = &bpage->fpage;
    
    /* Update access time */
    if (PF_access_time != NULL) {
        int i;
        for (i = 0; i < PF_buffer_pool_size; i++) {
            /* Find the buffer slot - simplified approach */
            if (bpage->page == pagenum) {
                PF_access_time[i] = PF_time_counter;
                break;
            }
        }
    }
    
    return PFE_OK;
}

/* Enhanced internal allocation with replacement strategy */
static int PFbufInternalAllocEnhanced(PFbpage **bpage, int (*writefcn)(), int replace_strategy)
{
    PFbpage *tbpage;
    int error;
    static int num_allocated = 0;
    
    /* Try free list first */
    if (PFfreebpage != NULL) {
        *bpage = PFfreebpage;
        PFfreebpage = (*bpage)->nextpage;
    }
    /* Allocate new buffer if under limit */
    else if (num_allocated < PF_buffer_pool_size) {
        if ((*bpage = (PFbpage *)malloc(sizeof(PFbpage))) == NULL) {
            *bpage = NULL;
            PFerrno = PFE_NOMEM;
            return PFerrno;
        }
        num_allocated++;
    }
    /* Need to replace a page */
    else {
        *bpage = NULL;
        
        /* Choose victim based on replacement strategy */
        if (replace_strategy == PF_REPLACE_LRU) {
            /* LRU: Find least recently used (oldest access time) */
            tbpage = PFlastbpage;
            PFbpage *victim = NULL;
            long oldest_time = PF_time_counter + 1;
            
            for (tbpage = PFlastbpage; tbpage != NULL; tbpage = tbpage->prevpage) {
                if (!tbpage->fixed) {
                    /* Find the access time for this page */
                    long access_time = 0;
                    int i;
                    for (i = 0; i < PF_buffer_pool_size; i++) {
                        if (PF_access_time[i] < oldest_time) {
                            oldest_time = PF_access_time[i];
                            victim = tbpage;
                        }
                    }
                }
            }
            
            if (victim == NULL) {
                /* Fallback: use last page */
                for (tbpage = PFlastbpage; tbpage != NULL; tbpage = tbpage->prevpage) {
                    if (!tbpage->fixed) {
                        victim = tbpage;
                        break;
                    }
                }
            }
            
            tbpage = victim;
        }
        else {
            /* MRU: Find most recently used (newest access time) */
            tbpage = PFfirstbpage;
            PFbpage *victim = NULL;
            long newest_time = 0;
            
            for (tbpage = PFfirstbpage; tbpage != NULL; tbpage = tbpage->nextpage) {
                if (!tbpage->fixed) {
                    /* Use first unfixed page (most recently used) */
                    victim = tbpage;
                    break;
                }
            }
            
            if (victim == NULL) {
                /* Fallback: use first page */
                for (tbpage = PFfirstbpage; tbpage != NULL; tbpage = tbpage->nextpage) {
                    if (!tbpage->fixed) {
                        victim = tbpage;
                        break;
                    }
                }
            }
            
            tbpage = victim;
        }
        
        if (tbpage == NULL) {
            PFerrno = PFE_NOBUF;
            return PFerrno;
        }
        
        /* Write out dirty page - PHYSICAL WRITE */
        if (tbpage->dirty) {
            PF_stats.physical_writes++;
            if ((error = (*writefcn)(tbpage->fd, tbpage->page, &tbpage->fpage)) != PFE_OK)
                return error;
        }
        tbpage->dirty = FALSE;
        
        /* Remove from hash table */
        if ((error = PFhashDelete(tbpage->fd, tbpage->page)) != PFE_OK)
            return error;
        
        /* Unlink from buffer list */
        PFbufUnlink(tbpage);
        
        *bpage = tbpage;
    }
    
    /* Link as head of used list */
    PFbufLinkHead(*bpage);
    return PFE_OK;
}

/* Enhanced unfix with statistics */
int PFbufUnfixEnhanced(int fd, int pagenum, int dirty)
{
    PFbpage *bpage;
    
    if ((bpage = PFhashFind(fd, pagenum)) == NULL) {
        PFerrno = PFE_PAGENOTINBUF;
        return PFerrno;
    }
    
    if (!bpage->fixed) {
        PFerrno = PFE_PAGEUNFIXED;
        return PFerrno;
    }
    
    if (dirty) {
        bpage->dirty = TRUE;
        PF_stats.logical_writes++;
        PF_stats.pages_accessed++;
    }
    
    bpage->fixed = FALSE;
    
    /* Update access time */
    PF_time_counter++;
    if (PF_access_time != NULL) {
        int i;
        for (i = 0; i < PF_buffer_pool_size; i++) {
            if (bpage->page == pagenum) {
                PF_access_time[i] = PF_time_counter;
                break;
            }
        }
    }
    
    PFbufUnlink(bpage);
    PFbufLinkHead(bpage);
    
    return PFE_OK;
}

/* Forward declaration */
static int PFbufInternalAllocEnhanced(PFbpage **bpage, int (*writefcn)(), int replace_strategy);

