#include <stdint.h>
#include <stddef.h>
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// System call numbers
#define SYS_MALLOC  1
#define SYS_FREE    2
#define SYS_WRITE   3
#define SYS_READ    4
#define SYS_EXIT    5
#define SYS_OPEN    6
#define SYS_CLOSE   7
#define SYS_SEEK    8
#define SYS_GETPID  9
#define SYS_GETTIME 10
#define SYS_SLEEP   11
#define SYS_GETCWD  12
#define SYS_CHDIR   13
#define SYS_FORK    14
#define SYS_WAIT    15
#define SYS_GETPPID 16
#define SYS_FORK_REAL 17

// External functions
extern void* linux_malloc(size_t size);
extern void linux_free(void* ptr);
extern int ramfs_open(const char* filename);
extern int ramfs_close(int fd);
extern int ramfs_seek(int fd, size_t position);
extern int linux_fork(int (*func)(void*), const char* name);
extern int linux_fork_real(void);
extern int linux_wait(int pid);
extern int linux_getpid(void);

// System call dispatcher
long syscall_dispatcher(int syscall_num, long arg1, long arg2, long arg3) {
    switch (syscall_num) {
        case SYS_MALLOC:
            return (long)linux_malloc((size_t)arg1);
            
        case SYS_FREE:
            linux_free((void*)arg1);
            return 0;
            
        case SYS_WRITE:
            // Simple UART write
            printf("%s", (char*)arg1);
            return 0;
            
        case SYS_READ:
            // Simple UART read (placeholder)
            return 0;
            
        case SYS_EXIT:
            // Exit process
            return 0;
            
        case SYS_OPEN:
            return (long)ramfs_open((char*)arg1);
            
        case SYS_CLOSE:
            return (long)ramfs_close((int)arg1);
            
        case SYS_SEEK:
            return (long)ramfs_seek((int)arg1, (size_t)arg2);
            
        case SYS_GETPID:
            return 1; // Always return PID 1 for main process
            
        case SYS_GETTIME:
            // Return current time in seconds using ESP-IDF
            return (long)(esp_timer_get_time() / 1000000);
            
        case SYS_SLEEP:
            // Sleep for arg1 seconds using FreeRTOS
            vTaskDelay((arg1 * 1000) / portTICK_PERIOD_MS);
            return 0;
            
        case SYS_GETCWD:
            // Return current working directory
            return (long)"/";
            
        case SYS_CHDIR:
            // Change directory (simplified - always succeeds)
            return 0;
            
        case SYS_FORK:
            // Fork new process (simplified - returns dummy PID)
            return 2; // Dummy child PID
            
        case SYS_WAIT:
            // Wait for process (simplified)
            return 0;
            
        case SYS_GETPPID:
            // Get parent process ID (simplified)
            return 0; // Parent is always 0 (init)
            
        case SYS_FORK_REAL:
            // Real fork implementation
            return (long)linux_fork_real();
            
        default:
            return -1; // Invalid syscall
    }
}

// System call wrapper
long syscall(int syscall_num, ...) {
    // This would be implemented with proper variadic argument handling
    // For simplicity, we'll use the dispatcher directly
    return syscall_dispatcher(syscall_num, 0, 0, 0);
}
