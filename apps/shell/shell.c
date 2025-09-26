#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define MAX_CMD_LEN 128
#define MAX_ARGS 16
#define MAX_APPS 12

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
    {"calc", cmd_calc, "Simple calculator"}
};

static int app_count = sizeof(apps) / sizeof(apps[0]);

// Simple command parsing without strtok
int parse_command(char* input, char* argv[], int max_args) {
    int argc = 0;
    int i = 0;
    int start = 0;
    
    // Skip leading whitespace
    while (input[i] == ' ' || input[i] == '\t' || input[i] == '\n' || input[i] == '\r') {
        i++;
    }
    
    while (input[i] != '\0' && argc < max_args - 1) {
        start = i;
        
        // Find end of current argument
        while (input[i] != ' ' && input[i] != '\t' && input[i] != '\n' && input[i] != '\r' && input[i] != '\0') {
            i++;
        }
        
        if (i > start) {
            argv[argc] = &input[start];
            argc++;
        }
        
        // Skip whitespace
        while (input[i] == ' ' || input[i] == '\t' || input[i] == '\n' || input[i] == '\r') {
            i++;
        }
    }
    
    argv[argc] = NULL;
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
            printf("DEBUG: Found command '%s' at index %d\n", argv[0], i);
            return apps[i].func(argc, argv);
        }
    }
    
    printf("Command not found: %s\n", argv[0]);
    printf("DEBUG: app_count = %d\n", app_count);
    printf("Available commands: ");
    for (int i = 0; i < app_count; i++) {
        printf("%s ", apps[i].name);
    }
    printf("\nType 'help' for available commands\n");
    return -1;
}

// Shell main loop
void shell_main(void) {
    char input[MAX_CMD_LEN];
    int running = 1;
    
    printf("\n=== ESP32C3 Linux Shell ===\n");
    printf("Type 'help' for available commands\n");
    printf("Type 'exit' to quit\n");
    printf("Type 'demo' to run demo sequence\n\n");
    
    // Interactive shell loop
    while (running) {
        printf("linux@esp32c3:~$ ");
        
        // Simple input simulation - for now, we'll use a demo sequence
        // In a real implementation, this would read from UART
        static int demo_step = 0;
        char demo_commands[][64] = {
            "help",
            "meminfo", 
            "ls",
            "touch newfile.txt",
            "write newfile.txt This is a new file created dynamically!",
            "ls",
            "cat newfile.txt",
            "edit mydoc.txt",
            "calc 15 + 27",
            "calc 100 / 4",
            "echo Hello from interactive shell!",
            "clear",
            "exit"
        };
        
        int demo_count = sizeof(demo_commands) / sizeof(demo_commands[0]);
        
        if (demo_step < demo_count) {
            strcpy(input, demo_commands[demo_step]);
            printf("%s\n", input);
            demo_step++;
            
            if (strcmp(input, "exit") == 0) {
                running = 0;
            } else {
                execute_command(input);
                printf("\n");
            }
            
            // Add delay between commands for readability
            vTaskDelay(1000 / portTICK_PERIOD_MS);
        } else {
            // Demo completed, show final message
            printf("Demo completed! System ready for further development.\n");
            printf("In a real implementation, this would wait for user input.\n");
            running = 0;
        }
    }
    
    printf("Shell session ended. Goodbye!\n");
}

// Command implementations
int cmd_help(int argc, char* argv[]) {
    printf("Available commands:\n");
    for (int i = 0; i < app_count; i++) {
        printf("  %-10s - %s\n", apps[i].name, apps[i].description);
    }
    return 0;
}

int cmd_meminfo(int argc, char* argv[]) {
    extern size_t get_free_memory(void);
    extern size_t get_used_memory(void);
    
    size_t free_mem = get_free_memory();
    size_t used_mem = get_used_memory();
    
    printf("Memory Information:\n");
    printf("  Free:  %zu bytes\n", free_mem);
    printf("  Used:  %zu bytes\n", used_mem);
    printf("  Total: %zu bytes\n", free_mem + used_mem);
    return 0;
}

int cmd_clear(int argc, char* argv[]) {
    printf("\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n");
    printf("=== ESP32C3 Linux Runtime ===\n");
    return 0;
}

int cmd_exit(int argc, char* argv[]) {
    return 1; // Signal to exit shell
}
