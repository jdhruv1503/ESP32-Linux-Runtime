#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// External fork functions
extern int linux_fork(int (*func)(void*), const char* name);
extern int linux_wait(int pid);
extern int linux_getpid(void);
extern void linux_ps(void);

// Child process function
int child_process(void* arg) {
    int pid = linux_getpid();
    printf("Child process (PID %d) started\n", pid);
    
    // Simulate some work
    for (int i = 0; i < 5; i++) {
        printf("Child %d: Working... %d/5\n", pid, i + 1);
        vTaskDelay(500 / portTICK_PERIOD_MS);
    }
    
    printf("Child process (PID %d) finished\n", pid);
    return 42; // Exit code
}

// Another child process
int worker_process(void* arg) {
    int pid = linux_getpid();
    printf("Worker process (PID %d) started\n", pid);
    
    // Simulate different work
    for (int i = 0; i < 3; i++) {
        printf("Worker %d: Processing task %d\n", pid, i + 1);
        vTaskDelay(300 / portTICK_PERIOD_MS);
    }
    
    printf("Worker process (PID %d) finished\n", pid);
    return 0;
}

int cmd_fork_demo(int argc, char* argv[]) {
    printf("=== Fork Demo - Process Management ===\n\n");
    
    int parent_pid = linux_getpid();
    printf("Parent process (PID %d) starting fork demo\n", parent_pid);
    
    // Show initial process list
    printf("\nInitial process list:\n");
    linux_ps();
    
    // Fork first child
    printf("\nForking first child process...\n");
    int child1_pid = linux_fork((void*)child_process, "child1");
    
    if (child1_pid > 0) {
        printf("Parent: Forked child with PID %d\n", child1_pid);
    } else {
        printf("Parent: Failed to fork child\n");
        return -1;
    }
    
    // Fork second child
    printf("\nForking second child process...\n");
    int child2_pid = linux_fork((void*)worker_process, "worker1");
    
    if (child2_pid > 0) {
        printf("Parent: Forked worker with PID %d\n", child2_pid);
    } else {
        printf("Parent: Failed to fork worker\n");
        return -1;
    }
    
    // Show process list after forking
    printf("\nProcess list after forking:\n");
    linux_ps();
    
    // Wait for children
    printf("\nParent: Waiting for children to complete...\n");
    
    // Wait for first child
    int exit_code1 = linux_wait(child1_pid);
    if (exit_code1 >= 0) {
        printf("Parent: Child %d exited with code %d\n", child1_pid, exit_code1);
    }
    
    // Wait for second child
    int exit_code2 = linux_wait(child2_pid);
    if (exit_code2 >= 0) {
        printf("Parent: Worker %d exited with code %d\n", child2_pid, exit_code2);
    }
    
    // Show final process list
    printf("\nFinal process list:\n");
    linux_ps();
    
    printf("\n=== Fork Demo Complete ===\n");
    return 0;
}

int cmd_ps(int argc, char* argv[]) {
    printf("Process List:\n");
    linux_ps();
    return 0;
}
