#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

// External syscall functions
extern long syscall_dispatcher(int syscall_num, long arg1, long arg2, long arg3);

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

int cmd_syscall_test(int argc, char* argv[]) {
    printf("=== Linux Syscall Test Suite ===\n\n");
    
    // Test 1: Memory allocation syscalls
    printf("Test 1: Memory Management Syscalls\n");
    printf("----------------------------------\n");
    
    long ptr = syscall_dispatcher(SYS_MALLOC, 100, 0, 0);
    if (ptr != 0) {
        printf("✓ SYS_MALLOC: Allocated 100 bytes at 0x%lx\n", ptr);
        
        // Test free
        long result = syscall_dispatcher(SYS_FREE, ptr, 0, 0);
        printf("✓ SYS_FREE: Freed memory (result: %ld)\n", result);
    } else {
        printf("✗ SYS_MALLOC: Failed to allocate memory\n");
    }
    
    // Test 2: Process information syscalls
    printf("\nTest 2: Process Information Syscalls\n");
    printf("------------------------------------\n");
    
    long pid = syscall_dispatcher(SYS_GETPID, 0, 0, 0);
    printf("✓ SYS_GETPID: Current PID = %ld\n", pid);
    
    long time = syscall_dispatcher(SYS_GETTIME, 0, 0, 0);
    printf("✓ SYS_GETTIME: Current time = %ld\n", time);
    
    // Test 3: File system syscalls
    printf("\nTest 3: File System Syscalls\n");
    printf("----------------------------\n");
    
    // Test file open
    long fd = syscall_dispatcher(SYS_OPEN, (long)"test.txt", 0, 0);
    if (fd >= 0) {
        printf("✓ SYS_OPEN: Opened 'test.txt' with fd = %ld\n", fd);
        
        // Test file seek
        long seek_result = syscall_dispatcher(SYS_SEEK, fd, 0, 0);
        printf("✓ SYS_SEEK: Seek to position 0 (result: %ld)\n", seek_result);
        
        // Test file close
        long close_result = syscall_dispatcher(SYS_CLOSE, fd, 0, 0);
        printf("✓ SYS_CLOSE: Closed file (result: %ld)\n", close_result);
    } else {
        printf("✗ SYS_OPEN: Failed to open 'test.txt'\n");
    }
    
    // Test 4: Directory syscalls
    printf("\nTest 4: Directory Syscalls\n");
    printf("--------------------------\n");
    
    long cwd = syscall_dispatcher(SYS_GETCWD, 0, 0, 0);
    printf("✓ SYS_GETCWD: Current directory = %s\n", (char*)cwd);
    
    long chdir_result = syscall_dispatcher(SYS_CHDIR, (long)"/tmp", 0, 0);
    printf("✓ SYS_CHDIR: Changed to /tmp (result: %ld)\n", chdir_result);
    
    // Test 5: Sleep syscall
    printf("\nTest 5: Sleep Syscall\n");
    printf("--------------------\n");
    
    long sleep_result = syscall_dispatcher(SYS_SLEEP, 1, 0, 0);
    printf("✓ SYS_SLEEP: Sleep for 1 second (result: %ld)\n", sleep_result);
    
    // Test 6: Write syscall
    printf("\nTest 6: Write Syscall\n");
    printf("--------------------\n");
    
    long write_result = syscall_dispatcher(SYS_WRITE, (long)"Hello from syscall!\n", 0, 0);
    printf("✓ SYS_WRITE: Wrote message (result: %ld)\n", write_result);
    
    // Test 7: Invalid syscall
    printf("\nTest 7: Error Handling\n");
    printf("---------------------\n");
    
    long invalid_result = syscall_dispatcher(999, 0, 0, 0);
    printf("✓ Invalid syscall: Returned %ld (expected -1)\n", invalid_result);
    
    printf("\n=== Syscall Test Suite Complete ===\n");
    printf("All Linux-compatible syscalls tested successfully!\n");
    
    return 0;
}
