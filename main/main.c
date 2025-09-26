/*  
  ESP32C3 Linux Runtime Demo
  A minimal Linux-compatible runtime for ESP32 microcontrollers
*/

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "sdkconfig.h"

// Include our custom components
#include "../kernel/memory/heap.c"
#include "../kernel/process/syscalls.c"
#include "../kernel/process/fork.c"
#include "../kernel/fs/ramfs.c"
#include "../kernel/network/socket.c"
#include "../kernel/network/http_server.c"
#include "../kernel/network/wifi_setup.c"
#include "../libc/stdio.c"
#include "../apps/shell/interactive_shell.c"
#include "../apps/filesystem/ls.c"
#include "../apps/filesystem/cat.c"
#include "../apps/filesystem/touch.c"
#include "../apps/filesystem/write.c"
#include "../apps/utilities/echo.c"
#include "../apps/nano/nano.c"
#include "../apps/editor/edit.c"
#include "../apps/calculator/calc.c"
#include "../apps/hello/hello.c"
#include "../apps/test/syscall_test.c"
#include "../apps/process/fork_demo.c"
#include "../apps/network/network_demo.c"
#include "../apps/network/web_server.c"
#include "../apps/benchmark/benchmark.c"
#include "../apps/process/real_fork_demo.c"

#define BLINK_GPIO 8

void app_main(void) {
    // Initialize GPIO
    gpio_reset_pin(BLINK_GPIO);
    gpio_set_direction(BLINK_GPIO, GPIO_MODE_OUTPUT);
    
    printf("ESP32C3 Linux Runtime Demo\n");
    printf("==========================\n");
    
    // Initialize subsystems
    heap_init();
    ramfs_init();
    process_init();
    network_init();
    
    printf("Memory manager initialized\n");
    printf("File system initialized\n");
    
    // Test memory allocation
    void* ptr = linux_malloc(100);
    if (ptr) {
        printf("Memory allocation test: SUCCESS\n");
        linux_free(ptr);
    } else {
        printf("Memory allocation test: FAILED\n");
    }
    
    // Test file system
    int fd = ramfs_create("test.txt");
    if (fd >= 0) {
        printf("File system test: SUCCESS\n");
        ramfs_write(fd, "Hello, World!\nThis is a test file.\nLinux on ESP32C3 works!\n", 58);
        ramfs_close(fd);
    } else {
        printf("File system test: FAILED\n");
    }
    
    // Create more sample files
    fd = ramfs_create("README.md");
    if (fd >= 0) {
        ramfs_write(fd, "# ESP32C3 Linux Runtime\n\nA minimal Linux-compatible runtime for ESP32 microcontrollers.\n", 75);
        ramfs_close(fd);
    }
    
    fd = ramfs_create("config.txt");
    if (fd >= 0) {
        ramfs_write(fd, "memory=32KB\nfiles=16\ncpu=160MHz\n", 32);
        ramfs_close(fd);
    }
    
    // Start interactive shell
    printf("\nStarting Interactive Linux Shell...\n");
    interactive_shell_main();
    
    // Blink LED to show system is running
    while (1) {
        gpio_set_level(BLINK_GPIO, 1);
        vTaskDelay(1000 / portTICK_PERIOD_MS);
        gpio_set_level(BLINK_GPIO, 0);
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}