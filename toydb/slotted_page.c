/* slotted_page.c: Slotted-page implementation for variable-length records */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pflayer/pf.h"
#include "slotted_page.h"

/* Insert a record into a slotted page file */
int SP_InsertRecord(int fd, char *record, int rec_len, int *rec_id)
{
    int pagenum;
    char *pagebuf;
    SlottedPageHeader *header;
    SlotEntry *slots;
    int i;
    int found = 0;
    int slot_index = -1;
    
    /* Try to find a page with enough space */
    pagenum = -1;
    int first_page = 1;
    while (1) {
        int result;
        if (first_page) {
            result = PF_GetFirstPage(fd, &pagenum, &pagebuf);
            first_page = 0;
        } else {
            result = PF_GetNextPage(fd, &pagenum, &pagebuf);
        }
        
        if (result != PFE_OK) {
            break;  /* No more pages or file is empty */
        }
        
        header = (SlottedPageHeader *)pagebuf;
        
        /* Validate header */
        if (header->free_space_offset < SLOTTED_PAGE_HEADER_SIZE || 
            header->free_space_offset > PF_PAGE_SIZE) {
            PF_UnfixPage(fd, pagenum, FALSE);
            continue;  /* Invalid page, skip */
        }
        
        /* Calculate current slot array position */
        int current_slot_array_end = SLOTTED_PAGE_HEADER_SIZE + 
                                     header->num_slots * sizeof(SlotEntry);
        
        /* Calculate available space */
        int available = header->free_space_offset - current_slot_array_end;
        
        if (available < 0) {
            PF_UnfixPage(fd, pagenum, FALSE);
            continue;  /* Invalid page state */
        }
        
        /* Need space for record + potentially one new slot entry */
        int space_needed = rec_len;
        int free_slot_found = 0;
        
        /* Check if there's a free slot we can reuse */
        slots = (SlotEntry *)(pagebuf + SLOTTED_PAGE_HEADER_SIZE);
        for (i = 0; i < header->num_slots; i++) {
            if (slots[i].length == 0) {
                free_slot_found = 1;
                break;
            }
        }
        
        if (!free_slot_found) {
            space_needed += sizeof(SlotEntry);
        }
        
        if (available >= space_needed) {
            found = 1;
            break;
        }
        
        PF_UnfixPage(fd, pagenum, FALSE);
    }
    
    /* If no page found, allocate new one */
    if (!found) {
        if (PF_AllocPage(fd, &pagenum, &pagebuf) != PFE_OK) {
            PF_PrintError("SP_InsertRecord: PF_AllocPage");
            return -1;
        }
        
        /* Initialize new page */
        memset(pagebuf, 0, PF_PAGE_SIZE);
        header = (SlottedPageHeader *)pagebuf;
        header->num_slots = 0;
        header->free_space_offset = PF_PAGE_SIZE;  /* Start from end of page */
        header->slot_array_offset = SLOTTED_PAGE_HEADER_SIZE;  /* Slot array starts after header */
    }
    
    slots = (SlotEntry *)(pagebuf + SLOTTED_PAGE_HEADER_SIZE);
    
    /* Find free slot or add new one */
    slot_index = -1;
    for (i = 0; i < header->num_slots; i++) {
        if (slots[i].length == 0) {
            slot_index = i;
            break;
        }
    }
    
    if (slot_index == -1) {
        /* Need to add new slot */
        slot_index = header->num_slots;
        header->num_slots++;
    }
    
    /* Calculate record position (grow from end) */
    header->free_space_offset -= rec_len;
    
    /* Bounds check */
    if (header->free_space_offset < SLOTTED_PAGE_HEADER_SIZE + 
        header->num_slots * sizeof(SlotEntry)) {
        /* Not enough space - this shouldn't happen if check above was correct */
        PF_UnfixPage(fd, pagenum, FALSE);
        return -1;
    }
    
    /* Copy record data */
    if (header->free_space_offset + rec_len <= PF_PAGE_SIZE) {
        memcpy(pagebuf + header->free_space_offset, record, rec_len);
    } else {
        PF_UnfixPage(fd, pagenum, FALSE);
        return -1;
    }
    
    /* Update slot */
    slots[slot_index].offset = header->free_space_offset;
    slots[slot_index].length = rec_len;
    
    *rec_id = (pagenum << 16) | slot_index;
    
    PF_UnfixPage(fd, pagenum, TRUE);
    return 0;
}

/* Delete a record */
int SP_DeleteRecord(int fd, int rec_id)
{
    int pagenum = rec_id >> 16;
    int slot_index = rec_id & 0xFFFF;
    char *pagebuf;
    SlottedPageHeader *header;
    SlotEntry *slots;
    
    if (PF_GetThisPage(fd, pagenum, &pagebuf) != PFE_OK) {
        PF_PrintError("SP_DeleteRecord: PF_GetThisPage");
        return -1;
    }
    
    header = (SlottedPageHeader *)pagebuf;
    slots = (SlotEntry *)(pagebuf + SLOTTED_PAGE_HEADER_SIZE);
    
    if (slot_index >= header->num_slots || slots[slot_index].length == 0) {
        PF_UnfixPage(fd, pagenum, FALSE);
        return -1;
    }
    
    /* Mark slot as free */
    slots[slot_index].length = 0;
    
    PF_UnfixPage(fd, pagenum, TRUE);
    return 0;
}

/* Get a record */
int SP_GetRecord(int fd, int rec_id, char *record, int *rec_len)
{
    int pagenum = rec_id >> 16;
    int slot_index = rec_id & 0xFFFF;
    char *pagebuf;
    SlottedPageHeader *header;
    SlotEntry *slots;
    
    if (PF_GetThisPage(fd, pagenum, &pagebuf) != PFE_OK) {
        PF_PrintError("SP_GetRecord: PF_GetThisPage");
        return -1;
    }
    
    header = (SlottedPageHeader *)pagebuf;
    slots = (SlotEntry *)(pagebuf + SLOTTED_PAGE_HEADER_SIZE);
    
    if (slot_index >= header->num_slots || slots[slot_index].length == 0) {
        PF_UnfixPage(fd, pagenum, FALSE);
        return -1;
    }
    
    *rec_len = slots[slot_index].length;
    if (*rec_len > 0 && *rec_len < PF_PAGE_SIZE) {
        memcpy(record, pagebuf + slots[slot_index].offset, *rec_len);
    } else {
        PF_UnfixPage(fd, pagenum, FALSE);
        return -1;
    }
    
    PF_UnfixPage(fd, pagenum, FALSE);
    return 0;
}

/* Get next record (sequential scan) */
int SP_GetNextRecord(int fd, int *rec_id, char *record, int *rec_len)
{
    static int current_page = -1;
    static int current_slot = 0;
    char *pagebuf;
    SlottedPageHeader *header;
    SlotEntry *slots;
    
    if (*rec_id == -1) {
        /* Start new scan */
        current_page = -1;
        current_slot = 0;
    } else {
        current_page = *rec_id >> 16;
        current_slot = (*rec_id & 0xFFFF) + 1;
    }
    
    /* Find next valid record */
    while (1) {
        if (current_page == -1) {
            if (PF_GetFirstPage(fd, &current_page, &pagebuf) != PFE_OK) {
                return -1; /* EOF */
            }
        } else {
            if (PF_GetThisPage(fd, current_page, &pagebuf) != PFE_OK) {
                /* Try next page */
                if (PF_GetNextPage(fd, &current_page, &pagebuf) != PFE_OK) {
                    return -1; /* EOF */
                }
                current_slot = 0;
            }
        }
        
        header = (SlottedPageHeader *)pagebuf;
        slots = (SlotEntry *)(pagebuf + SLOTTED_PAGE_HEADER_SIZE);
        
        /* Check current slot */
        if (current_slot < header->num_slots && slots[current_slot].length > 0) {
            *rec_id = (current_page << 16) | current_slot;
            *rec_len = slots[current_slot].length;
            if (*rec_len > 0 && *rec_len < PF_PAGE_SIZE) {
                memcpy(record, pagebuf + slots[current_slot].offset, *rec_len);
            } else {
                PF_UnfixPage(fd, current_page, FALSE);
                current_slot++;
                continue;
            }
            PF_UnfixPage(fd, current_page, FALSE);
            current_slot++;
            return 0;
        }
        
        PF_UnfixPage(fd, current_page, FALSE);
        current_slot = 0;
        /* Continue to next page */
    }
}

/* Get statistics */
int SP_GetStats(int fd, SP_Stats *stats)
{
    int pagenum = -1;
    char *pagebuf;
    SlottedPageHeader *header;
    int i;
    long total_space = 0;
    long used_space = 0;
    int page_count = 0;
    
    memset(stats, 0, sizeof(SP_Stats));
    
    pagenum = -1;
    int first = 1;
    while (1) {
        int result;
        if (first) {
            result = PF_GetFirstPage(fd, &pagenum, &pagebuf);
            first = 0;
        } else {
            result = PF_GetNextPage(fd, &pagenum, &pagebuf);
        }
        
        if (result != PFE_OK) {
            break;  /* No more pages */
        }
        
        header = (SlottedPageHeader *)pagebuf;
        SlotEntry *slots = (SlotEntry *)(pagebuf + SLOTTED_PAGE_HEADER_SIZE);
        
        page_count++;
        total_space += SLOTTED_PAGE_DATA_SIZE;
        
        /* Calculate used space */
        for (i = 0; i < header->num_slots; i++) {
            if (slots[i].length > 0) {
                used_space += slots[i].length;
            }
        }
        
        PF_UnfixPage(fd, pagenum, FALSE);
    }
    
    stats->total_pages = page_count;
    stats->used_pages = page_count;
    stats->total_space = total_space;
    stats->used_space = used_space;
    stats->free_space = total_space - used_space;
    if (total_space > 0) {
        stats->utilization = (double)used_space / total_space * 100.0;
    }
    
    return 0;
}

/* Print statistics */
void SP_PrintStats(SP_Stats *stats)
{
    printf("\n=== Slotted Page Statistics ===\n");
    printf("Total Pages: %d\n", stats->total_pages);
    printf("Total Space: %ld bytes\n", stats->total_space);
    printf("Used Space: %ld bytes\n", stats->used_space);
    printf("Free Space: %ld bytes\n", stats->free_space);
    printf("Utilization: %.2f%%\n", stats->utilization);
    printf("================================\n\n");
}

/* File operations - wrapper around PF layer */
int SP_CreateFile(char *fname)
{
    return PF_CreateFile(fname);
}

int SP_DestroyFile(char *fname)
{
    return PF_DestroyFile(fname);
}

int SP_OpenFile(char *fname)
{
    return PF_OpenFile(fname);
}

int SP_CloseFile(int fd)
{
    return PF_CloseFile(fd);
}

