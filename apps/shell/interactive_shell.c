#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"

#define MAX_CMD_LEN 128
#define MAX_ARGS 16
#define MAX_APPS 21

typedef struct {
    char name[16];
    int (*func)(int argc, char* argv[]);
    char description[64];
} app_entry_t;

// Forward declarations
int cmd_ls(int argc, char* argv[]);
int cmd_cat(int argc, char* argv[]);
int cmd_echo(int argc, char* argv[]);
int cmd_help(int argc, char* argv[]);
int cmd_nano(int argc, char* argv[]);
int cmd_meminfo(int argc, char* argv[]);
int cmd_clear(int argc, char* argv[]);
int cmd_exit(int argc, char* argv[]);
int cmd_touch(int argc, char* argv[]);
int cmd_write(int argc, char* argv[]);
int cmd_edit(int argc, char* argv[]);
int cmd_calc(int argc, char* argv[]);
int cmd_hello(int argc, char* argv[]);
int cmd_syscall_test(int argc, char* argv[]);
int cmd_fork_demo(int argc, char* argv[]);
int cmd_ps(int argc, char* argv[]);
int cmd_network_demo(int argc, char* argv[]);
int cmd_netstat(int argc, char* argv[]);
int cmd_http_server(int argc, char* argv[]);
int cmd_web_server(int argc, char* argv[]);
int cmd_benchmark(int argc, char* argv[]);
int cmd_real_fork_demo(int argc, char* argv[]);

// Application registry
static app_entry_t apps[] = {
    {"ls", cmd_ls, "List directory contents"},
    {"cat", cmd_cat, "Display file contents"},
    {"echo", cmd_echo, "Echo arguments"},
    {"help", cmd_help, "Show available commands"},
    {"nano", cmd_nano, "Text editor"},
    {"meminfo", cmd_meminfo, "Show memory information"},
    {"clear", cmd_clear, "Clear screen"},
    {"exit", cmd_exit, "Exit shell"},
    {"touch", cmd_touch, "Create empty file"},
    {"write", cmd_write, "Write content to file"},
    {"edit", cmd_edit, "Edit file with content"},
    {"calc", cmd_calc, "Simple calculator"},
    {"hello", cmd_hello, "Hello world application"},
    {"test", cmd_syscall_test, "Test Linux syscalls"},
    {"fork", cmd_fork_demo, "Fork demo - process management"},
    {"ps", cmd_ps, "List running processes"},
    {"net", cmd_network_demo, "Network demo - socket programming"},
    {"netstat", cmd_netstat, "Show network connections"},
    {"http", cmd_http_server, "HTTP server demo"},
    {"web", cmd_web_server, "Real web server (accessible from phone)"},
    {"bench", cmd_benchmark, "System performance benchmark"},
    {"rfork", cmd_real_fork_demo, "Real fork() implementation demo"}
};

static int app_count = sizeof(apps) / sizeof(apps[0]);

// Simple command parsing without strtok
int parse_command(char* input, char* argv[], int max_args) {
    int argc = 0;
    int i = 0;
    
    // Skip leading whitespace
    while (input[i] == ' ' || input[i] == '\t') i++;
    
    while (input[i] != '\0' && argc < max_args) {
        argv[argc] = &input[i];
        argc++;
        
        // Find end of current argument
        while (input[i] != '\0' && input[i] != ' ' && input[i] != '\t') {
            i++;
        }
        
        // Null terminate current argument
        if (input[i] != '\0') {
            input[i] = '\0';
            i++;
        }
        
        // Skip whitespace
        while (input[i] == ' ' || input[i] == '\t') i++;
    }
    
    return argc;
}

// Find and execute command
int execute_command(char* input) {
    char* argv[MAX_ARGS];
    int argc = parse_command(input, argv, MAX_ARGS);
    
    if (argc == 0) {
        return 0; // Empty command
    }
    
    // Find the command
    for (int i = 0; i < app_count; i++) {
        if (strcmp(argv[0], apps[i].name) == 0) {
            return apps[i].func(argc, argv);
        }
    }
    
    printf("Command not found: %s\n", argv[0]);
    printf("Type 'help' for available commands\n");
    return -1;
}

// Interactive shell with demo commands (no UART conflicts)
void interactive_shell_main(void) {
    char input[MAX_CMD_LEN];
    
    printf("\n=== ESP32C3 Interactive Linux Shell ===\n");
    printf("Running demo commands to showcase functionality\n\n");
    
    // Demo sequence of commands
    const char* demo_commands[] = {
        "help",
        "meminfo",
        "ls",
        "bench",
        "rfork",
        "ps",
        "net",
        "netstat",
        "web",
        "exit"
    };
    
    int demo_count = sizeof(demo_commands) / sizeof(demo_commands[0]);
    
    for (int i = 0; i < demo_count; i++) {
        printf("linux@esp32c3:~$ %s\n", demo_commands[i]);
        strcpy(input, demo_commands[i]);
        
        if (strcmp(input, "exit") == 0) {
            printf("Demo completed! Goodbye!\n");
            break;
        } else {
            execute_command(input);
        }
        
        printf("\n");
        vTaskDelay(2000 / portTICK_PERIOD_MS); // Delay between commands
    }
}

// Command implementations
int cmd_help(int argc, char* argv[]) {
    printf("Available commands:\n");
    for (int i = 0; i < app_count; i++) {
        printf("  %-10s - %s\n", apps[i].name, apps[i].description);
    }
    return 0;
}

int cmd_clear(int argc, char* argv[]) {
    printf("\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n");
    printf("=== ESP32C3 Linux Runtime ===\n");
    return 0;
}

int cmd_exit(int argc, char* argv[]) {
    printf("Shell session ended. Goodbye!\n");
    return 0;
}

int cmd_meminfo(int argc, char* argv[]) {
    extern size_t get_free_memory(void);
    printf("Memory Information:\n");
    printf("  Free:  %zu bytes\n", get_free_memory());
    printf("  Used:  %zu bytes\n", 32768 - get_free_memory());
    printf("  Total: 32768 bytes\n");
    return 0;
}