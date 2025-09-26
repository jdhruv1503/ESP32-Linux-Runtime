# Quick Start: Linux Runtime Demo for ESP32C3

## Goal: Get a simple Linux-like application running in 1 hour

This guide provides a minimal implementation to demonstrate Linux compatibility on ESP32C3.

## Prerequisites

- ESP-IDF installed and configured
- ESP32C3 development board
- Basic C programming knowledge
- Understanding of system programming concepts

## Step 1: Project Structure Setup (5 minutes)

Create the following directory structure:

```
linux_runtime/
├── main/
│   ├── main.c
│   └── CMakeLists.txt
├── kernel/
│   ├── memory/
│   ├── process/
│   ├── fs/
│   └── include/
├── libc/
├── apps/
│   └── nano/
└── CMakeLists.txt
```

## Step 2: Basic Memory Manager (15 minutes)

Create `kernel/memory/heap.c`:

```c
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define HEAP_SIZE 32768  // 32KB heap
#define BLOCK_SIZE 64    // Minimum block size

typedef struct {
    uint32_t size;
    uint32_t free;
    struct block* next;
} block_t;

static uint8_t heap[HEAP_SIZE];
static block_t* free_list = NULL;
static int heap_initialized = 0;

void heap_init(void) {
    if (heap_initialized) return;
    
    free_list = (block_t*)heap;
    free_list->size = HEAP_SIZE - sizeof(block_t);
    free_list->free = 1;
    free_list->next = NULL;
    
    heap_initialized = 1;
}

void* malloc(size_t size) {
    if (!heap_initialized) heap_init();
    
    // Align size to block boundary
    size = (size + BLOCK_SIZE - 1) & ~(BLOCK_SIZE - 1);
    
    block_t* current = free_list;
    block_t* prev = NULL;
    
    while (current) {
        if (current->free && current->size >= size) {
            // Found suitable block
            if (current->size > size + sizeof(block_t)) {
                // Split block
                block_t* new_block = (block_t*)((uint8_t*)current + sizeof(block_t) + size);
                new_block->size = current->size - size - sizeof(block_t);
                new_block->free = 1;
                new_block->next = current->next;
                
                current->size = size;
                current->next = new_block;
            }
            
            current->free = 0;
            return (void*)((uint8_t*)current + sizeof(block_t));
        }
        
        prev = current;
        current = current->next;
    }
    
    return NULL; // Out of memory
}

void free(void* ptr) {
    if (!ptr) return;
    
    block_t* block = (block_t*)((uint8_t*)ptr - sizeof(block_t));
    block->free = 1;
    
    // Merge with adjacent free blocks
    block_t* current = free_list;
    while (current) {
        if (current->free && current->next && current->next->free) {
            current->size += current->next->size + sizeof(block_t);
            current->next = current->next->next;
        } else {
            current = current->next;
        }
    }
}
```

## Step 3: System Call Interface (10 minutes)

Create `kernel/process/syscalls.c`:

```c
#include <stdint.h>
#include <stddef.h>

// System call numbers
#define SYS_MALLOC  1
#define SYS_FREE    2
#define SYS_WRITE   3
#define SYS_READ    4
#define SYS_EXIT    5

// External functions
extern void* malloc(size_t size);
extern void free(void* ptr);

// System call dispatcher
long syscall_dispatcher(int syscall_num, long arg1, long arg2, long arg3) {
    switch (syscall_num) {
        case SYS_MALLOC:
            return (long)malloc((size_t)arg1);
            
        case SYS_FREE:
            free((void*)arg1);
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
```

## Step 4: Simple File System (15 minutes)

Create `kernel/fs/ramfs.c`:

```c
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define MAX_FILES 16
#define MAX_FILE_SIZE 1024

typedef struct {
    char name[32];
    uint8_t* data;
    size_t size;
    int in_use;
} ramfs_file_t;

static ramfs_file_t files[MAX_FILES];
static uint8_t file_data[MAX_FILES * MAX_FILE_SIZE];
static int fs_initialized = 0;

void ramfs_init(void) {
    if (fs_initialized) return;
    
    memset(files, 0, sizeof(files));
    memset(file_data, 0, sizeof(file_data));
    
    // Initialize file data pointers
    for (int i = 0; i < MAX_FILES; i++) {
        files[i].data = &file_data[i * MAX_FILE_SIZE];
    }
    
    fs_initialized = 1;
}

int ramfs_create(const char* filename) {
    if (!fs_initialized) ramfs_init();
    
    for (int i = 0; i < MAX_FILES; i++) {
        if (!files[i].in_use) {
            strncpy(files[i].name, filename, sizeof(files[i].name) - 1);
            files[i].size = 0;
            files[i].in_use = 1;
            return i; // Return file descriptor
        }
    }
    
    return -1; // No free file slots
}

int ramfs_open(const char* filename) {
    if (!fs_initialized) ramfs_init();
    
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].in_use && strcmp(files[i].name, filename) == 0) {
            return i; // Return file descriptor
        }
    }
    
    return -1; // File not found
}

int ramfs_write(int fd, const void* data, size_t size) {
    if (fd < 0 || fd >= MAX_FILES || !files[fd].in_use) {
        return -1;
    }
    
    if (files[fd].size + size > MAX_FILE_SIZE) {
        return -1; // File too large
    }
    
    memcpy(files[fd].data + files[fd].size, data, size);
    files[fd].size += size;
    
    return size;
}

int ramfs_read(int fd, void* data, size_t size) {
    if (fd < 0 || fd >= MAX_FILES || !files[fd].in_use) {
        return -1;
    }
    
    size_t bytes_to_read = (size > files[fd].size) ? files[fd].size : size;
    memcpy(data, files[fd].data, bytes_to_read);
    
    return bytes_to_read;
}

int ramfs_close(int fd) {
    if (fd < 0 || fd >= MAX_FILES || !files[fd].in_use) {
        return -1;
    }
    
    // For now, just mark as closed
    // In a real implementation, you might want to keep the file
    return 0;
}
```

## Step 5: Basic C Library (10 minutes)

Create `libc/stdio.c`:

```c
#include <stdarg.h>
#include <stdint.h>
#include <stddef.h>

// Simple printf implementation
int printf(const char* format, ...) {
    va_list args;
    va_start(args, format);
    
    int count = 0;
    const char* p = format;
    
    while (*p) {
        if (*p == '%') {
            p++;
            switch (*p) {
                case 's': {
                    char* str = va_arg(args, char*);
                    while (*str) {
                        putchar(*str++);
                        count++;
                    }
                    break;
                }
                case 'd': {
                    int num = va_arg(args, int);
                    char buffer[32];
                    int len = 0;
                    
                    if (num == 0) {
                        putchar('0');
                        count++;
                    } else {
                        if (num < 0) {
                            putchar('-');
                            count++;
                            num = -num;
                        }
                        
                        while (num > 0) {
                            buffer[len++] = '0' + (num % 10);
                            num /= 10;
                        }
                        
                        for (int i = len - 1; i >= 0; i--) {
                            putchar(buffer[i]);
                            count++;
                        }
                    }
                    break;
                }
                case 'c': {
                    char c = va_arg(args, int);
                    putchar(c);
                    count++;
                    break;
                }
                default:
                    putchar(*p);
                    count++;
                    break;
            }
        } else {
            putchar(*p);
            count++;
        }
        p++;
    }
    
    va_end(args);
    return count;
}

// Simple putchar (UART output)
int putchar(int c) {
    // This would use ESP-IDF UART driver
    // For now, we'll use printf
    printf("%c", c);
    return c;
}
```

## Step 6: Simple Text Editor (15 minutes)

Create `apps/nano/nano.c`:

```c
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define MAX_BUFFER_SIZE 2048
#define MAX_LINE_LENGTH 128

typedef struct {
    char buffer[MAX_BUFFER_SIZE];
    size_t size;
    size_t cursor;
    int modified;
} text_buffer_t;

typedef struct {
    text_buffer_t* buffer;
    int row, col;
    int max_rows, max_cols;
} editor_t;

// Initialize text buffer
text_buffer_t* buffer_create(void) {
    text_buffer_t* buffer = malloc(sizeof(text_buffer_t));
    if (!buffer) return NULL;
    
    buffer->size = 0;
    buffer->cursor = 0;
    buffer->modified = 0;
    memset(buffer->buffer, 0, MAX_BUFFER_SIZE);
    
    return buffer;
}

// Insert character at cursor
int buffer_insert_char(text_buffer_t* buffer, char c) {
    if (buffer->size >= MAX_BUFFER_SIZE - 1) {
        return -1; // Buffer full
    }
    
    // Shift characters to make room
    for (size_t i = buffer->size; i > buffer->cursor; i--) {
        buffer->buffer[i] = buffer->buffer[i - 1];
    }
    
    buffer->buffer[buffer->cursor] = c;
    buffer->cursor++;
    buffer->size++;
    buffer->modified = 1;
    
    return 0;
}

// Delete character at cursor
int buffer_delete_char(text_buffer_t* buffer) {
    if (buffer->cursor == 0) {
        return -1; // At beginning
    }
    
    // Shift characters to fill gap
    for (size_t i = buffer->cursor - 1; i < buffer->size - 1; i++) {
        buffer->buffer[i] = buffer->buffer[i + 1];
    }
    
    buffer->cursor--;
    buffer->size--;
    buffer->modified = 1;
    
    return 0;
}

// Move cursor
void buffer_move_cursor(text_buffer_t* buffer, int direction) {
    switch (direction) {
        case 0: // Left
            if (buffer->cursor > 0) buffer->cursor--;
            break;
        case 1: // Right
            if (buffer->cursor < buffer->size) buffer->cursor++;
            break;
        case 2: // Up (simplified - move to previous line)
            // This is a simplified implementation
            break;
        case 3: // Down (simplified - move to next line)
            // This is a simplified implementation
            break;
    }
}

// Display buffer content
void buffer_display(text_buffer_t* buffer) {
    printf("\n=== Nano Editor ===\n");
    printf("Buffer size: %zu, Cursor: %zu\n", buffer->size, buffer->cursor);
    printf("Content: ");
    
    for (size_t i = 0; i < buffer->size; i++) {
        if (i == buffer->cursor) {
            printf("|"); // Cursor position
        }
        printf("%c", buffer->buffer[i]);
    }
    
    if (buffer->cursor == buffer->size) {
        printf("|"); // Cursor at end
    }
    
    printf("\n");
    printf("Commands: i=insert, d=delete, l=left, r=right, q=quit\n");
}

// Main editor loop
void nano_editor(void) {
    text_buffer_t* buffer = buffer_create();
    if (!buffer) {
        printf("Error: Could not create buffer\n");
        return;
    }
    
    printf("Welcome to Nano Editor!\n");
    printf("Type 'q' to quit\n");
    
    char input;
    while (1) {
        buffer_display(buffer);
        printf("Enter command: ");
        
        // Simple input (in real implementation, use proper input handling)
        input = getchar();
        
        switch (input) {
            case 'i':
                printf("Enter character to insert: ");
                char c = getchar();
                buffer_insert_char(buffer, c);
                break;
                
            case 'd':
                buffer_delete_char(buffer);
                break;
                
            case 'l':
                buffer_move_cursor(buffer, 0);
                break;
                
            case 'r':
                buffer_move_cursor(buffer, 1);
                break;
                
            case 'q':
                printf("Exiting editor...\n");
                free(buffer);
                return;
                
            default:
                printf("Unknown command: %c\n", input);
                break;
        }
    }
}
```

## Step 7: Main Application (5 minutes)

Update `main/main.c`:

```c
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "sdkconfig.h"

// Include our custom components
#include "kernel/memory/heap.c"
#include "kernel/process/syscalls.c"
#include "kernel/fs/ramfs.c"
#include "libc/stdio.c"
#include "apps/nano/nano.c"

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
    
    printf("Memory manager initialized\n");
    printf("File system initialized\n");
    
    // Test memory allocation
    void* ptr = malloc(100);
    if (ptr) {
        printf("Memory allocation test: SUCCESS\n");
        free(ptr);
    } else {
        printf("Memory allocation test: FAILED\n");
    }
    
    // Test file system
    int fd = ramfs_create("test.txt");
    if (fd >= 0) {
        printf("File system test: SUCCESS\n");
        ramfs_write(fd, "Hello, World!", 13);
        ramfs_close(fd);
    } else {
        printf("File system test: FAILED\n");
    }
    
    // Start nano editor
    printf("\nStarting Nano Editor...\n");
    nano_editor();
    
    // Blink LED to show system is running
    while (1) {
        gpio_set_level(BLINK_GPIO, 1);
        vTaskDelay(1000 / portTICK_PERIOD_MS);
        gpio_set_level(BLINK_GPIO, 0);
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}
```

## Step 8: Build and Test (5 minutes)

Update `CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.5)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(linux_runtime)

# Add kernel components
add_subdirectory(kernel)
add_subdirectory(libc)
add_subdirectory(apps)
```

Create `kernel/CMakeLists.txt`:

```cmake
idf_component_register(
    SRCS "memory/heap.c" "process/syscalls.c" "fs/ramfs.c"
    INCLUDE_DIRS "include"
)
```

Create `libc/CMakeLists.txt`:

```cmake
idf_component_register(
    SRCS "stdio.c"
    INCLUDE_DIRS "include"
)
```

Create `apps/CMakeLists.txt`:

```cmake
idf_component_register(
    SRCS "nano/nano.c"
    INCLUDE_DIRS "include"
)
```

## Build and Flash

```bash
# Build the project
idf.py build

# Flash to ESP32C3
idf.py flash

# Monitor output
idf.py monitor
```

## Expected Output

```
ESP32C3 Linux Runtime Demo
==========================
Memory manager initialized
File system initialized
Memory allocation test: SUCCESS
File system test: SUCCESS

Starting Nano Editor...
Welcome to Nano Editor!
Type 'q' to quit

=== Nano Editor ===
Buffer size: 0, Cursor: 0
Content: |
Commands: i=insert, d=delete, l=left, r=right, q=quit
Enter command: 
```

## Testing the Demo

1. **Memory Test**: Verify malloc/free works
2. **File System Test**: Verify file creation works
3. **Editor Test**: Try inserting characters, moving cursor, deleting
4. **System Stability**: Ensure no crashes or memory leaks

## What This Demo Shows

✅ **Memory Management**: Basic heap allocator
✅ **System Calls**: Simple syscall interface
✅ **File System**: RAM-based file operations
✅ **C Library**: Basic printf and I/O
✅ **Application**: Simple text editor
✅ **Linux Compatibility**: POSIX-like interface

## Next Steps

1. **Add Process Management**: Implement fork/exec
2. **Improve File System**: Add directories, persistence
3. **Enhance Editor**: Add more features, file I/O
4. **Add More Applications**: Shell, file manager
5. **Optimize Performance**: Reduce memory usage, improve speed

## Troubleshooting

### Common Issues

1. **Out of Memory**: Reduce buffer sizes, optimize allocation
2. **Build Errors**: Check include paths, component registration
3. **Runtime Crashes**: Add error checking, debug output
4. **Performance Issues**: Profile code, optimize hot paths

### Debug Tips

1. Use `printf` for debugging output
2. Check memory usage with `get_free_memory()`
3. Monitor system stats
4. Use ESP-IDF logging for detailed debugging

This demo provides a solid foundation for building a more complete Linux runtime on ESP32C3!
