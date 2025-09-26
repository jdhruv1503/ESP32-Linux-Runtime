#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// External functions
extern long syscall_dispatcher(int syscall_num, long arg1, long arg2, long arg3);
extern int linux_getpid(void);
extern void linux_ps(void);

// Syscall numbers
#define SYS_FORK_REAL 17

int cmd_real_fork_demo(int argc, char* argv[]) {
    printf("=== Real Fork Demo - Process Creation ===\n\n");
    
    int parent_pid = linux_getpid();
    printf("Parent process (PID %d) starting real fork demo\n\n", parent_pid);
    
    printf("Initial process list:\n");
    linux_ps();
    
    printf("\nCalling real fork()...\n");
    long child_pid = syscall_dispatcher(SYS_FORK_REAL, 0, 0, 0);
    
    if (child_pid > 0) {
        // Parent process
        printf("Parent (PID %d): Fork successful, child PID = %ld\n", parent_pid, child_pid);
        
        printf("\nProcess list after fork:\n");
        linux_ps();
        
        printf("\nParent: Waiting for child to complete...\n");
        vTaskDelay(5000 / portTICK_PERIOD_MS); // Wait for child
        
        printf("\nFinal process list:\n");
        linux_ps();
        
    } else if (child_pid == 0) {
        // Child process (this shouldn't happen in our implementation)
        printf("Child process: This should not be printed\n");
    } else {
        // Error
        printf("Fork failed with error code: %ld\n", child_pid);
    }
    
    printf("\n=== Real Fork Demo Complete ===\n");
    return 0;
}
