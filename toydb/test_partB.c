/* test_partB.c: Test program for Part B - Slotted-page structure */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pflayer/pf.h"
#include "slotted_page.h"

#define MAX_RECORD_LEN 500
#define NUM_RECORDS 1000

/* Parse student record from text file */
int parse_student_record(char *line, char *record, int *rec_len)
{
    /* Student record format: rollno;...; */
    /* For testing, we'll use variable length based on actual data */
    int len = strlen(line);
    if (len > MAX_RECORD_LEN) len = MAX_RECORD_LEN;
    
    memcpy(record, line, len);
    record[len] = '\0';
    *rec_len = len + 1; /* Include null terminator */
    
    return 0;
}

/* Test slotted-page with student data */
int test_slotted_page(char *student_file)
{
    FILE *fp;
    char line[1024];
    char record[MAX_RECORD_LEN];
    int rec_len;
    int rec_id;
    int fd;
    SP_Stats stats;
    int i;
    int max_record_len;
    
    printf("=== Part B: Slotted-Page Structure Test ===\n\n");
    
    /* Open student file */
    fp = fopen(student_file, "r");
    if (fp == NULL) {
        printf("Error: Cannot open student file %s\n", student_file);
        return -1;
    }
    
    /* Skip header line */
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return -1;
    }
    
    /* Create slotted-page file */
    if (SP_CreateFile("student_slotted.dat") != PFE_OK) {
        PF_PrintError("SP_CreateFile");
        fclose(fp);
        return -1;
    }
    
    fd = SP_OpenFile("student_slotted.dat");
    if (fd < 0) {
        PF_PrintError("SP_OpenFile");
        fclose(fp);
        return -1;
    }
    
    printf("Inserting records into slotted-page structure...\n");
    i = 0;
    while (fgets(line, sizeof(line), fp) != NULL && i < NUM_RECORDS) {
        line[strcspn(line, "\n")] = 0; /* Remove newline */
        if (parse_student_record(line, record, &rec_len) == 0) {
            if (SP_InsertRecord(fd, record, rec_len, &rec_id) == 0) {
                i++;
                if (i % 100 == 0) {
                    printf("  Inserted %d records...\n", i);
                }
            } else {
                printf("Warning: Failed to insert record %d\n", i);
            }
        }
    }
    printf("Inserted %d records\n", i);
    
    fclose(fp);
    
    /* Get statistics */
    SP_GetStats(fd, &stats);
    SP_PrintStats(&stats);
    
    SP_CloseFile(fd);
    
    /* Test with different max record lengths for static comparison */
    printf("\n=== Comparison with Static Record Management ===\n");
    printf("Max Record Length | Static Pages | Slotted Pages | Static Utilization | Slotted Utilization\n");
    printf("------------------|--------------|---------------|---------------------|---------------------\n");
    
    /* Calculate average record length from actual data */
    double avg_rec_len = (double)stats.used_space / i;
    
    for (max_record_len = 100; max_record_len <= 500; max_record_len += 100) {
        /* Static management: fixed record length, wastes space */
        int static_pages = (i * max_record_len + PF_PAGE_SIZE - 1) / PF_PAGE_SIZE;
        double static_util = (double)(i * avg_rec_len) / (static_pages * PF_PAGE_SIZE) * 100.0;
        if (static_util > 100.0) static_util = 100.0;
        
        printf("%17d | %12d | %13d | %19.2f%% | %19.2f%%\n",
               max_record_len, static_pages, stats.total_pages, 
               static_util, stats.utilization);
    }
    
    return 0;
}

int main(int argc, char *argv[])
{
    char *student_file = "../data1/student.txt";
    
    if (argc > 1) {
        student_file = argv[1];
    }
    
    PF_Init();
    
    if (test_slotted_page(student_file) != 0) {
        printf("Test failed\n");
        return 1;
    }
    
    /* Cleanup */
    SP_DestroyFile("student_slotted.dat");
    
    printf("\n=== Part B Testing Complete ===\n");
    printf("Results show space utilization comparison between static and slotted-page management.\n");
    
    return 0;
}

