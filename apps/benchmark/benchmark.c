#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"

// External functions
extern void* linux_malloc(size_t size);
extern void linux_free(void* ptr);
extern size_t get_free_memory(void);
extern int ramfs_create(const char* filename);
extern int ramfs_write(int fd, const void* data, size_t size);
extern int ramfs_close(int fd);

// Benchmark results
typedef struct {
    uint64_t malloc_time_us;
    uint64_t free_time_us;
    uint64_t file_create_time_us;
    uint64_t file_write_time_us;
    uint64_t file_close_time_us;
    uint64_t total_time_us;
    size_t memory_used;
    size_t memory_free;
} benchmark_results_t;

// Memory allocation benchmark
uint64_t benchmark_malloc_free(int iterations) {
    void* ptrs[100];
    uint64_t start_time = esp_timer_get_time();
    
    // Allocate memory
    for (int i = 0; i < iterations; i++) {
        ptrs[i % 100] = linux_malloc(64);
    }
    
    // Free memory
    for (int i = 0; i < iterations; i++) {
        if (ptrs[i % 100]) {
            linux_free(ptrs[i % 100]);
        }
    }
    
    uint64_t end_time = esp_timer_get_time();
    return end_time - start_time;
}

// File system benchmark
uint64_t benchmark_file_operations(int iterations) {
    uint64_t start_time = esp_timer_get_time();
    
    for (int i = 0; i < iterations; i++) {
        char filename[32];
        snprintf(filename, sizeof(filename), "bench_%d.txt", i);
        
        int fd = ramfs_create(filename);
        if (fd >= 0) {
            const char* data = "This is benchmark data for file operations testing.";
            ramfs_write(fd, data, strlen(data));
            ramfs_close(fd);
        }
    }
    
    uint64_t end_time = esp_timer_get_time();
    return end_time - start_time;
}

// System performance benchmark
benchmark_results_t run_system_benchmark(void) {
    benchmark_results_t results = {0};
    
    printf("=== ESP32C3 Linux Runtime Benchmark ===\n\n");
    
    // Memory benchmark
    printf("Running memory allocation benchmark...\n");
    results.malloc_time_us = benchmark_malloc_free(1000);
    results.memory_free = get_free_memory();
    results.memory_used = 32768 - results.memory_free;
    
    // File system benchmark
    printf("Running file system benchmark...\n");
    results.file_create_time_us = benchmark_file_operations(100);
    
    // Calculate total time
    results.total_time_us = results.malloc_time_us + results.file_create_time_us;
    
    return results;
}

int cmd_benchmark(int argc, char* argv[]) {
    printf("Starting system benchmark...\n\n");
    
    benchmark_results_t results = run_system_benchmark();
    
    printf("\n=== Benchmark Results ===\n");
    printf("Memory Operations (1000 alloc/free cycles):\n");
    printf("  Total time: %llu microseconds\n", results.malloc_time_us);
    printf("  Average per operation: %.2f microseconds\n", 
           (double)results.malloc_time_us / 2000.0);
    
    printf("\nFile System Operations (100 create/write/close cycles):\n");
    printf("  Total time: %llu microseconds\n", results.file_create_time_us);
    printf("  Average per operation: %.2f microseconds\n", 
           (double)results.file_create_time_us / 300.0);
    
    printf("\nMemory Usage:\n");
    printf("  Free memory: %zu bytes\n", results.memory_free);
    printf("  Used memory: %zu bytes\n", results.memory_used);
    printf("  Utilization: %.1f%%\n", 
           (results.memory_used * 100.0) / 32768.0);
    
    printf("\nOverall Performance:\n");
    printf("  Total benchmark time: %llu microseconds\n", results.total_time_us);
    printf("  Operations per second: %.0f\n", 
           2300.0 / ((double)results.total_time_us / 1000000.0));
    
    printf("\n=== Performance Summary ===\n");
    printf("✅ Memory allocation: %.2f μs/op\n", 
           (double)results.malloc_time_us / 2000.0);
    printf("✅ File operations: %.2f μs/op\n", 
           (double)results.file_create_time_us / 300.0);
    printf("✅ Memory efficiency: %.1f%% used\n", 
           (results.memory_used * 100.0) / 32768.0);
    printf("✅ System throughput: %.0f ops/sec\n", 
           2300.0 / ((double)results.total_time_us / 1000000.0));
    
    return 0;
}
