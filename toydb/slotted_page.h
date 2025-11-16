/* slotted_page.h: Slotted-page structure for variable-length records */
#ifndef SLOTTED_PAGE_H
#define SLOTTED_PAGE_H

#include "pf.h"

/* Slot entry structure */
typedef struct {
    short offset;    /* Offset of record from start of page data */
    short length;    /* Length of record */
} SlotEntry;

/* Slotted page header */
typedef struct {
    short num_slots;         /* Number of slots (records) in page */
    short free_space_offset;  /* Offset to free space (grows from end) */
    short slot_array_offset;  /* Offset to slot array (grows from start) */
    char data[1];            /* Start of data area */
} SlottedPageHeader;

#define SLOTTED_PAGE_HEADER_SIZE (sizeof(short) * 3)
#define SLOTTED_PAGE_DATA_SIZE (PF_PAGE_SIZE - SLOTTED_PAGE_HEADER_SIZE)

/* Maximum records per page (approximate, depends on record sizes) */
#define SP_MAX_SLOTS_PER_PAGE ((SLOTTED_PAGE_DATA_SIZE) / (sizeof(SlotEntry) + 10))

/* Slotted page file operations */
extern int SP_CreateFile(char *fname);
extern int SP_DestroyFile(char *fname);
extern int SP_OpenFile(char *fname);
extern int SP_CloseFile(int fd);

/* Record operations */
extern int SP_InsertRecord(int fd, char *record, int rec_len, int *rec_id);
extern int SP_DeleteRecord(int fd, int rec_id);
extern int SP_GetRecord(int fd, int rec_id, char *record, int *rec_len);
extern int SP_GetNextRecord(int fd, int *rec_id, char *record, int *rec_len);

/* Statistics */
typedef struct {
    int total_pages;
    int used_pages;
    long total_space;
    long used_space;
    long free_space;
    double utilization;
} SP_Stats;

extern int SP_GetStats(int fd, SP_Stats *stats);
extern void SP_PrintStats(SP_Stats *stats);

#endif /* SLOTTED_PAGE_H */

