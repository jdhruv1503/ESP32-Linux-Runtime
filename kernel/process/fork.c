#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define MAX_PROCESSES 8
#define STACK_SIZE 4096

typedef struct {
    TaskHandle_t task_handle;
    int pid;
    int parent_pid;
    char name[32];
    int status; // 0 = running, 1 = exited
    int exit_code;
} process_t;

static process_t processes[MAX_PROCESSES];
static int next_pid = 2; // Start from 2 (1 is main process)
static int process_count = 0;

// Function pointer type for process entry point
typedef int (*process_func_t)(void* arg);

// Forward declarations
void child_process_entry(void* pvParameters);

// Process entry point wrapper
void process_entry_wrapper(void* pvParameters) {
    process_func_t func = (process_func_t)pvParameters;
    int exit_code = func(NULL);
    
    // Find this task in the process table and mark as exited
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (processes[i].task_handle == xTaskGetCurrentTaskHandle()) {
            processes[i].status = 1;
            processes[i].exit_code = exit_code;
            printf("Process %d (PID %d) exited with code %d\n", 
                   i, processes[i].pid, exit_code);
            break;
        }
    }
    
    vTaskDelete(NULL);
}

// Initialize process management
void process_init(void) {
    memset(processes, 0, sizeof(processes));
    
    // Initialize main process (PID 1)
    processes[0].pid = 1;
    processes[0].parent_pid = 0;
    processes[0].task_handle = xTaskGetCurrentTaskHandle();
    strcpy(processes[0].name, "main");
    processes[0].status = 0;
    process_count = 1;
    
    printf("Process manager initialized\n");
}

// Fork a new process
int linux_fork(process_func_t func, const char* name) {
    if (process_count >= MAX_PROCESSES) {
        printf("fork: Maximum number of processes reached\n");
        return -1;
    }
    
    // Find free slot
    int slot = -1;
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (processes[i].pid == 0) {
            slot = i;
            break;
        }
    }
    
    if (slot == -1) {
        printf("fork: No free process slots\n");
        return -1;
    }
    
    // Create new task
    BaseType_t result = xTaskCreate(
        process_entry_wrapper,
        name,
        STACK_SIZE,
        (void*)func,
        tskIDLE_PRIORITY + 1,
        &processes[slot].task_handle
    );
    
    if (result != pdPASS) {
        printf("fork: Failed to create task\n");
        return -1;
    }
    
    // Initialize process entry
    processes[slot].pid = next_pid++;
    processes[slot].parent_pid = linux_getpid(); // Get actual parent PID
    strncpy(processes[slot].name, name, sizeof(processes[slot].name) - 1);
    processes[slot].status = 0;
    processes[slot].exit_code = 0;
    process_count++;
    
    printf("fork: Created process %d (PID %d) - %s\n", 
           slot, processes[slot].pid, name);
    
    return processes[slot].pid;
}

// Real fork() implementation that returns different values for parent/child
int linux_fork_real(void) {
    if (process_count >= MAX_PROCESSES) {
        return -1; // Error
    }
    
    // Find free slot
    int slot = -1;
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (processes[i].pid == 0) {
            slot = i;
            break;
        }
    }
    
    if (slot == -1) {
        return -1; // Error
    }
    
    // Create new task for child process
    BaseType_t result = xTaskCreate(
        child_process_entry,
        "child",
        STACK_SIZE,
        (void*)(long)slot,
        tskIDLE_PRIORITY + 1,
        &processes[slot].task_handle
    );
    
    if (result != pdPASS) {
        return -1; // Error
    }
    
    // Initialize process entry
    processes[slot].pid = next_pid++;
    processes[slot].parent_pid = linux_getpid();
    strcpy(processes[slot].name, "child");
    processes[slot].status = 0;
    processes[slot].exit_code = 0;
    process_count++;
    
    // Return child PID to parent, 0 to child
    return processes[slot].pid;
}

// Child process entry point
void child_process_entry(void* pvParameters) {
    int slot = (int)(long)pvParameters;
    
    // Child process runs here
    printf("Child process (PID %d) started\n", processes[slot].pid);
    
    // Simulate some work
    for (int i = 0; i < 3; i++) {
        printf("Child %d: Working... %d/3\n", processes[slot].pid, i + 1);
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
    
    printf("Child process (PID %d) finished\n", processes[slot].pid);
    
    // Mark as exited
    processes[slot].status = 1;
    processes[slot].exit_code = 0;
    
    vTaskDelete(NULL);
}

// Wait for a process to exit
int linux_wait(int pid) {
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (processes[i].pid == pid) {
            if (processes[i].status == 1) {
                // Process already exited
                int exit_code = processes[i].exit_code;
                processes[i].pid = 0; // Free slot
                process_count--;
                return exit_code;
            } else {
                // Process still running, wait a bit
                vTaskDelay(100 / portTICK_PERIOD_MS);
                return -1; // Still running
            }
        }
    }
    
    printf("wait: Process %d not found\n", pid);
    return -1;
}

// Get current process ID
int linux_getpid(void) {
    TaskHandle_t current = xTaskGetCurrentTaskHandle();
    
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (processes[i].task_handle == current) {
            return processes[i].pid;
        }
    }
    
    return 1; // Default to main process
}

// List all processes
void linux_ps(void) {
    printf("PID\tPPID\tSTATUS\tNAME\n");
    printf("---\t----\t------\t----\n");
    
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (processes[i].pid != 0) {
            printf("%d\t%d\t%s\t%s\n", 
                   processes[i].pid,
                   processes[i].parent_pid,
                   processes[i].status == 0 ? "RUN" : "EXIT",
                   processes[i].name);
        }
    }
}
