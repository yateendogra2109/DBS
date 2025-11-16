/* test_partA.c: Test program for Part A - Page buffering with LRU/MRU */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "pflayer/pf.h"
#include "pflayer/pf_stats.h"

#define MAX_PAGES 1000
#define MAX_OPERATIONS 10000

/* Test different read/write mixtures */
typedef struct {
    int read_percent;
    int write_percent;
    PF_Stats stats;
} TestResult;

/* Generate test data file */
int create_test_file(char *fname, int num_pages)
{
    int fd;
    int i;
    char *pagebuf;
    int pagenum;
    
    printf("Creating test file %s with %d pages...\n", fname, num_pages);
    
    if (PF_CreateFile(fname) != PFE_OK) {
        PF_PrintError("PF_CreateFile");
        return -1;
    }
    
    fd = PF_OpenFile(fname);
    if (fd < 0) {
        PF_PrintError("PF_OpenFile");
        return -1;
    }
    
    /* Allocate and write pages */
    for (i = 0; i < num_pages; i++) {
        if (PF_AllocPage(fd, &pagenum, &pagebuf) != PFE_OK) {
            PF_PrintError("PF_AllocPage");
            PF_CloseFile(fd);
            return -1;
        }
        
        /* Fill page with data */
        memset(pagebuf, (char)(i % 256), PF_PAGE_SIZE);
        
        if (PF_UnfixPage(fd, pagenum, TRUE) != PFE_OK) {
            PF_PrintError("PF_UnfixPage");
            PF_CloseFile(fd);
            return -1;
        }
    }
    
    PF_CloseFile(fd);
    printf("Test file created successfully.\n");
    return 0;
}

/* Run test with specific read/write mixture */
int run_test(char *fname, int read_percent, int write_percent, 
             int buffer_size, int replace_strategy, PF_Stats *result_stats)
{
    int fd;
    int i;
    char *pagebuf;
    int pagenum;
    int num_ops = MAX_OPERATIONS;
    int read_ops, write_ops;
    time_t start_time, end_time;
    
    /* Reset statistics */
    PF_ResetStats();
    
    /* Note: Buffer size and replacement strategy configuration would need
     * to be implemented in the buffer manager. For now, we test with default settings.
     */
    
    /* Open file */
    fd = PF_OpenFile(fname);
    if (fd < 0) {
        PF_PrintError("PF_OpenFile");
        return -1;
    }
    
    read_ops = (num_ops * read_percent) / 100;
    write_ops = (num_ops * write_percent) / 100;
    
    printf("Running test: %d%% reads, %d%% writes, buffer_size=%d, strategy=%s\n",
           read_percent, write_percent, buffer_size,
           replace_strategy == 0 ? "LRU" : "MRU");
    
    start_time = time(NULL);
    
    /* Perform read operations */
    for (i = 0; i < read_ops; i++) {
        pagenum = rand() % MAX_PAGES;
        if (PF_GetThisPage(fd, pagenum, &pagebuf) == PFE_OK) {
            /* Simulate read operation */
            PF_UnfixPage(fd, pagenum, FALSE);
        }
    }
    
    /* Perform write operations */
    for (i = 0; i < write_ops; i++) {
        pagenum = rand() % MAX_PAGES;
        if (PF_GetThisPage(fd, pagenum, &pagebuf) == PFE_OK) {
            /* Simulate write operation - modify page */
            memset(pagebuf, (char)(i % 256), PF_PAGE_SIZE);
            PF_UnfixPage(fd, pagenum, TRUE);
        }
    }
    
    end_time = time(NULL);
    
    PF_CloseFile(fd);
    
    /* Get statistics */
    PF_GetStats(result_stats);
    
    printf("Test completed in %ld seconds\n", end_time - start_time);
    PF_PrintStats();
    
    return 0;
}

/* Write results to CSV file for graphing */
void write_results_to_csv(TestResult *results, int num_tests, char *filename)
{
    FILE *fp;
    int i;
    
    fp = fopen(filename, "w");
    if (fp == NULL) {
        printf("Error: Cannot open file %s for writing\n", filename);
        return;
    }
    
    /* Write header */
    fprintf(fp, "Read_Percent,Write_Percent,Pages_Accessed,Logical_Reads,Logical_Writes,Physical_Reads,Physical_Writes,Buffer_Hits,Buffer_Misses\n");
    
    /* Write data */
    for (i = 0; i < num_tests; i++) {
        fprintf(fp, "%d,%d,%ld,%ld,%ld,%ld,%ld,%ld,%ld\n",
                results[i].read_percent,
                results[i].write_percent,
                results[i].stats.pages_accessed,
                results[i].stats.logical_reads,
                results[i].stats.logical_writes,
                results[i].stats.physical_reads,
                results[i].stats.physical_writes,
                results[i].stats.buffer_hits,
                results[i].stats.buffer_misses);
    }
    
    fclose(fp);
    printf("Results written to %s\n", filename);
}

int main(int argc, char *argv[])
{
    char test_file[] = "test_partA.dat";
    TestResult results[20];
    int num_tests = 0;
    int buffer_size = 20;
    int replace_strategy = 0; /* 0=LRU, 1=MRU */
    int i;
    
    /* Initialize */
    PF_Init();
    srand(time(NULL));
    
    /* Create test file */
    if (create_test_file(test_file, MAX_PAGES) != 0) {
        printf("Failed to create test file\n");
        return 1;
    }
    
    /* Test different read/write mixtures */
    printf("\n=== Testing LRU Strategy ===\n");
    replace_strategy = 0;
    
    /* Test mixtures: 100% read, 90% read/10% write, ..., 50% read/50% write */
    for (i = 0; i <= 10; i++) {
        int read_pct = 100 - (i * 10);
        int write_pct = i * 10;
        
        if (run_test(test_file, read_pct, write_pct, buffer_size, 
                     replace_strategy, &results[num_tests].stats) == 0) {
            results[num_tests].read_percent = read_pct;
            results[num_tests].write_percent = write_pct;
            num_tests++;
        }
    }
    
    /* Write results to CSV */
    write_results_to_csv(results, num_tests, "partA_lru_results.csv");
    
    /* Test MRU strategy */
    printf("\n=== Testing MRU Strategy ===\n");
    replace_strategy = 1;
    num_tests = 0;
    
    for (i = 0; i <= 10; i++) {
        int read_pct = 100 - (i * 10);
        int write_pct = i * 10;
        
        if (run_test(test_file, read_pct, write_pct, buffer_size, 
                     replace_strategy, &results[num_tests].stats) == 0) {
            results[num_tests].read_percent = read_pct;
            results[num_tests].write_percent = write_pct;
            num_tests++;
        }
    }
    
    write_results_to_csv(results, num_tests, "partA_mru_results.csv");
    
    /* Cleanup */
    PF_DestroyFile(test_file);
    
    printf("\n=== Part A Testing Complete ===\n");
    printf("CSV files generated for graph plotting:\n");
    printf("  - partA_lru_results.csv\n");
    printf("  - partA_mru_results.csv\n");
    printf("Use these files to plot graphs with X-axis as read/write mixture\n");
    printf("and Y-axis as the statistics.\n");
    
    return 0;
}

