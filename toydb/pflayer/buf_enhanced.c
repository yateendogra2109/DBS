/* buf_enhanced.c: Enhanced buffer management with LRU/MRU and configurable size */
/* This extends the original buf.c with minimal changes */
#include <stdio.h>
#include <stdlib.h>
#include "pf.h"
#include "pftypes.h"
#include "pf_stats.h"

/* Global configuration */
static int PF_buffer_pool_size_config = PF_MAX_BUFS;
static int PF_replace_strategy_config = 0; /* 0=LRU, 1=MRU */

/* Access time tracking for LRU/MRU */
static long PF_access_counter = 0;
static long *PF_page_access_time = NULL;

/* Set buffer pool size */
void PF_SetBufferPoolSize(int size)
{
    if (size > 0 && size <= 1000) { /* Reasonable limit */
        PF_buffer_pool_size_config = size;
    }
}

/* Set replacement strategy */
void PF_SetReplaceStrategy(int strategy)
{
    if (strategy == 0 || strategy == 1) {
        PF_replace_strategy_config = strategy;
    }
}

/* Get buffer pool size */
int PF_GetBufferPoolSize()
{
    return PF_buffer_pool_size_config;
}

/* Enhanced victim selection based on strategy */
static PFbpage *PFbufSelectVictim()
{
    PFbpage *tbpage;
    PFbpage *victim = NULL;
    long oldest_time = PF_access_counter + 1;
    long newest_time = 0;
    
    if (PF_replace_strategy_config == 0) {
        /* LRU: Find least recently used (go from tail) */
        for (tbpage = PFlastbpage; tbpage != NULL; tbpage = tbpage->prevpage) {
            if (!tbpage->fixed) {
                /* Use the last (least recently used) unfixed page */
                victim = tbpage;
                break;
            }
        }
    } else {
        /* MRU: Find most recently used (go from head) */
        for (tbpage = PFfirstbpage; tbpage != NULL; tbpage = tbpage->nextpage) {
            if (!tbpage->fixed) {
                /* Use the first (most recently used) unfixed page */
                victim = tbpage;
                break;
            }
        }
    }
    
    return victim;
}

/* Enhanced internal allocation with configurable buffer size and strategy */
int PFbufInternalAllocEnhanced(PFbpage **bpage, int (*writefcn)())
{
    PFbpage *tbpage;
    int error;
    extern int PFnumbpage;
    extern PFbpage *PFfreebpage;
    extern PFbpage *PFfirstbpage;
    extern PFbpage *PFlastbpage;
    
    /* Update access counter */
    PF_access_counter++;
    
    /* Try free list first */
    if (PFfreebpage != NULL) {
        *bpage = PFfreebpage;
        PFfreebpage = (*bpage)->nextpage;
    }
    /* Allocate new if under configured limit */
    else if (PFnumbpage < PF_buffer_pool_size_config) {
        if ((*bpage = (PFbpage *)malloc(sizeof(PFbpage))) == NULL) {
            *bpage = NULL;
            PFerrno = PFE_NOMEM;
            return PFerrno;
        }
        PFnumbpage++;
    }
    /* Need to replace */
    else {
        *bpage = NULL;
        
        /* Select victim based on strategy */
        tbpage = PFbufSelectVictim();
        
        if (tbpage == NULL) {
            PFerrno = PFE_NOBUF;
            return PFerrno;
        }
        
        /* Write out dirty page - track physical write */
        if (tbpage->dirty) {
            PF_IncPhysicalWrites();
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

