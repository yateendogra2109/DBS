/* test_partC.c: Test program for Part C - Index construction evaluation */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "pflayer/pf.h"
#include "pflayer/pf_stats.h"
#include "amlayer/am.h"
#include "amlayer/testam.h"

#define MAX_RECORDS 10000

/* Results structure for each method */
typedef struct {
    char method_name[50];
    long completion_time;  /* in seconds (or milliseconds for precision) */
    long pages_accessed;
    long physical_reads;
    long physical_writes;
    int num_records;
} MethodResult;

/* Parse roll number from student record */
int parse_rollno(char *line, int *rollno)
{
    char *token;
    char line_copy[1024];
    
    strcpy(line_copy, line);
    token = strtok(line_copy, ";");
    if (token != NULL) {
        *rollno = atoi(token);
        return 0;
    }
    return -1;
}

/* Method 1: Bulk load from existing file */
int method1_bulk_load(char *student_file, char *index_file, MethodResult *result)
{
    FILE *fp;
    char line[1024];
    int rollno;
    int fd;
    int i = 0;
    time_t start, end;
    char index_fname[256];
    PF_Stats stats;
    
    printf("\nMethod 1: Bulk load from existing file\n");
    printf("----------------------------------------\n");
    
    /* Reset statistics */
    PF_ResetStats();
    
    /* Create index - AM creates file with .0 extension */
    if (AM_CreateIndex(index_file, 0, 'i', sizeof(int)) != AME_OK) {
        printf("Error creating index\n");
        return -1;
    }
    
    /* Open the index file (AM creates it as fileName.indexNo) */
    sprintf(index_fname, "%s.0", index_file);
    fd = PF_OpenFile(index_fname);
    if (fd < 0) {
        PF_PrintError("PF_OpenFile");
        return -1;
    }
    
    /* Read student file */
    fp = fopen(student_file, "r");
    if (fp == NULL) {
        printf("Error opening student file %s\n", student_file);
        PF_CloseFile(fd);
        return -1;
    }
    
    /* Skip header */
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        PF_CloseFile(fd);
        return -1;
    }
    
    start = time(NULL);
    
    /* Insert all records */
    while (fgets(line, sizeof(line), fp) != NULL && i < MAX_RECORDS) {
        if (parse_rollno(line, &rollno) == 0) {
            if (AM_InsertEntry(fd, 'i', sizeof(int), (char *)&rollno, 
                              IntToRecId(i)) == AME_OK) {
                i++;
            }
        }
    }
    
    end = time(NULL);
    
    fclose(fp);
    PF_CloseFile(fd);
    
    /* Get statistics */
    PF_GetStats(&stats);
    
    /* Store results */
    strcpy(result->method_name, "Bulk Load");
    result->completion_time = end - start;
    result->pages_accessed = stats.pages_accessed;
    result->physical_reads = stats.physical_reads;
    result->physical_writes = stats.physical_writes;
    result->num_records = i;
    
    printf("Inserted %d records\n", i);
    printf("Completion Time: %ld seconds\n", result->completion_time);
    printf("Pages Accessed: %ld\n", result->pages_accessed);
    printf("Physical Reads: %ld\n", result->physical_reads);
    printf("Physical Writes: %ld\n", result->physical_writes);
    
    return 0;
}

/* Method 2: Incremental insert */
int method2_incremental(char *student_file, char *index_file, MethodResult *result)
{
    FILE *fp;
    char line[1024];
    int rollno;
    int fd;
    int i = 0;
    time_t start, end;
    char index_fname[256];
    PF_Stats stats;
    
    printf("\nMethod 2: Incremental insert\n");
    printf("------------------------------\n");
    
    /* Reset statistics */
    PF_ResetStats();
    
    /* Create empty index */
    if (AM_CreateIndex(index_file, 0, 'i', sizeof(int)) != AME_OK) {
        printf("Error creating index\n");
        return -1;
    }
    
    /* Open the index file */
    sprintf(index_fname, "%s.0", index_file);
    fd = PF_OpenFile(index_fname);
    if (fd < 0) {
        PF_PrintError("PF_OpenFile");
        return -1;
    }
    
    /* Read student file */
    fp = fopen(student_file, "r");
    if (fp == NULL) {
        printf("Error opening student file %s\n", student_file);
        PF_CloseFile(fd);
        return -1;
    }
    
    /* Skip header */
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        PF_CloseFile(fd);
        return -1;
    }
    
    start = time(NULL);
    
    /* Insert records one by one (incremental) */
    while (fgets(line, sizeof(line), fp) != NULL && i < MAX_RECORDS) {
        if (parse_rollno(line, &rollno) == 0) {
            if (AM_InsertEntry(fd, 'i', sizeof(int), (char *)&rollno, 
                              IntToRecId(i)) == AME_OK) {
                i++;
                if (i % 500 == 0) {
                    printf("  Inserted %d records...\n", i);
                }
            }
        }
    }
    
    end = time(NULL);
    
    fclose(fp);
    PF_CloseFile(fd);
    
    /* Get statistics */
    PF_GetStats(&stats);
    
    /* Store results */
    strcpy(result->method_name, "Incremental Insert");
    result->completion_time = end - start;
    result->pages_accessed = stats.pages_accessed;
    result->physical_reads = stats.physical_reads;
    result->physical_writes = stats.physical_writes;
    result->num_records = i;
    
    printf("Inserted %d records\n", i);
    printf("Completion Time: %ld seconds\n", result->completion_time);
    printf("Pages Accessed: %ld\n", result->pages_accessed);
    printf("Physical Reads: %ld\n", result->physical_reads);
    printf("Physical Writes: %ld\n", result->physical_writes);
    
    return 0;
}

/* Method 3: Bulk load with sorted data (optimized bulk-loading) */
int method3_bulk_load_sorted(char *student_file, char *index_file, MethodResult *result)
{
    FILE *fp;
    char line[1024];
    int *rollnos;
    int i, j;
    int count = 0;
    int rollno;
    int fd;
    time_t start, end, sort_start, sort_end;
    int temp;
    char index_fname[256];
    PF_Stats stats;
    
    printf("\nMethod 3: Bulk load with pre-sorted data (optimized)\n");
    printf("------------------------------------------------------\n");
    
    /* Read all roll numbers into array */
    fp = fopen(student_file, "r");
    if (fp == NULL) {
        printf("Error opening student file %s\n", student_file);
        return -1;
    }
    
    rollnos = (int *)malloc(MAX_RECORDS * sizeof(int));
    if (rollnos == NULL) {
        printf("Memory allocation failed\n");
        fclose(fp);
        return -1;
    }
    
    /* Skip header */
    if (fgets(line, sizeof(line), fp) == NULL) {
        free(rollnos);
        fclose(fp);
        return -1;
    }
    
    /* Read roll numbers */
    while (fgets(line, sizeof(line), fp) != NULL && count < MAX_RECORDS) {
        if (parse_rollno(line, &rollno) == 0) {
            rollnos[count++] = rollno;
        }
    }
    fclose(fp);
    
    /* Sort roll numbers */
    printf("Sorting %d records...\n", count);
    sort_start = time(NULL);
    for (i = 0; i < count - 1; i++) {
        for (j = 0; j < count - i - 1; j++) {
            if (rollnos[j] > rollnos[j + 1]) {
                temp = rollnos[j];
                rollnos[j] = rollnos[j + 1];
                rollnos[j + 1] = temp;
            }
        }
    }
    sort_end = time(NULL);
    printf("Sorting completed in %ld seconds\n", sort_end - sort_start);
    
    /* Reset statistics before index operations */
    PF_ResetStats();
    
    /* Create index */
    if (AM_CreateIndex(index_file, 0, 'i', sizeof(int)) != AME_OK) {
        printf("Error creating index\n");
        free(rollnos);
        return -1;
    }
    
    /* Open the index file */
    sprintf(index_fname, "%s.0", index_file);
    fd = PF_OpenFile(index_fname);
    if (fd < 0) {
        PF_PrintError("PF_OpenFile");
        free(rollnos);
        return -1;
    }
    
    start = time(NULL);
    
    /* Bulk insert sorted data - this should be more efficient */
    printf("Inserting sorted records...\n");
    for (i = 0; i < count; i++) {
        if (AM_InsertEntry(fd, 'i', sizeof(int), (char *)&rollnos[i], 
                          IntToRecId(i)) == AME_OK) {
            if ((i + 1) % 500 == 0) {
                printf("  Inserted %d records...\n", i + 1);
            }
        }
    }
    
    end = time(NULL);
    
    PF_CloseFile(fd);
    
    /* Get statistics */
    PF_GetStats(&stats);
    
    /* Store results */
    strcpy(result->method_name, "Bulk Load (Sorted)");
    result->completion_time = end - start;  /* Only index construction time */
    result->pages_accessed = stats.pages_accessed;
    result->physical_reads = stats.physical_reads;
    result->physical_writes = stats.physical_writes;
    result->num_records = count;
    
    printf("Inserted %d records\n", count);
    printf("Completion Time: %ld seconds (index construction only)\n", result->completion_time);
    printf("Total Time (including sort): %ld seconds\n", end - sort_start);
    printf("Pages Accessed: %ld\n", result->pages_accessed);
    printf("Physical Reads: %ld\n", result->physical_reads);
    printf("Physical Writes: %ld\n", result->physical_writes);
    
    free(rollnos);
    return 0;
}

/* Write results to CSV file for graph generation */
void write_results_to_csv(MethodResult *results, int num_methods, char *filename)
{
    FILE *fp;
    int i;
    
    fp = fopen(filename, "w");
    if (fp == NULL) {
        printf("Error: Cannot open file %s for writing\n", filename);
        return;
    }
    
    /* Write header */
    fprintf(fp, "Method,Completion_Time,Pages_Accessed,Physical_Reads,Physical_Writes,Num_Records\n");
    
    /* Write data */
    for (i = 0; i < num_methods; i++) {
        fprintf(fp, "%s,%ld,%ld,%ld,%ld,%d\n",
                results[i].method_name,
                results[i].completion_time,
                results[i].pages_accessed,
                results[i].physical_reads,
                results[i].physical_writes,
                results[i].num_records);
    }
    
    fclose(fp);
    printf("\nResults written to %s\n", filename);
}

int main(int argc, char *argv[])
{
    char *student_file = "../data1/student.txt";
    MethodResult results[3];
    int num_methods = 0;
    
    if (argc > 1) {
        student_file = argv[1];
    }
    
    PF_Init();
    
    printf("========================================\n");
    printf("Part C: Index Construction Evaluation\n");
    printf("========================================\n");
    printf("Testing with file: %s\n", student_file);
    printf("Maximum records: %d\n\n", MAX_RECORDS);
    
    /* Method 1: Bulk load */
    if (method1_bulk_load(student_file, "index_method1", &results[num_methods]) == 0) {
        num_methods++;
    }
    
    /* Method 2: Incremental */
    if (method2_incremental(student_file, "index_method2", &results[num_methods]) == 0) {
        num_methods++;
    }
    
    /* Method 3: Bulk load sorted */
    if (method3_bulk_load_sorted(student_file, "index_method3", &results[num_methods]) == 0) {
        num_methods++;
    }
    
    /* Print comparison table */
    printf("\n========================================\n");
    printf("Comparison Summary\n");
    printf("========================================\n");
    printf("%-25s | %12s | %15s | %15s | %15s\n", 
           "Method", "Time (s)", "Pages Accessed", "Physical Reads", "Physical Writes");
    printf("-------------------------|--------------|-----------------|-----------------|-----------------\n");
    for (int i = 0; i < num_methods; i++) {
        printf("%-25s | %12ld | %15ld | %15ld | %15ld\n",
               results[i].method_name,
               results[i].completion_time,
               results[i].pages_accessed,
               results[i].physical_reads,
               results[i].physical_writes);
    }
    printf("========================================\n");
    
    /* Write results to CSV */
    write_results_to_csv(results, num_methods, "partC_results.csv");
    
    /* Cleanup */
    AM_DestroyIndex("index_method1", 0);
    AM_DestroyIndex("index_method2", 0);
    AM_DestroyIndex("index_method3", 0);
    
    printf("\n=== Part C Testing Complete ===\n");
    printf("Comparison of three methods:\n");
    printf("1. Bulk load from existing file\n");
    printf("2. Incremental insert\n");
    printf("3. Bulk load with pre-sorted data (optimized)\n");
    printf("\nUse plot_partC.py to generate graphs from partC_results.csv\n");
    
    return 0;
}

