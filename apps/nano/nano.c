#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

// External memory functions
extern void* linux_malloc(size_t size);
extern void linux_free(void* ptr);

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
    text_buffer_t* buffer = linux_malloc(sizeof(text_buffer_t));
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
    printf("Demo mode - creating sample document\n");
    
    // Demo: Insert some sample text
    const char* sample_text = "ESP32C3 Linux Runtime\n";
    for (int i = 0; sample_text[i] != '\0'; i++) {
        buffer_insert_char(buffer, sample_text[i]);
    }
    
    const char* more_text = "This is a text editor running on embedded hardware.\n";
    for (int i = 0; more_text[i] != '\0'; i++) {
        buffer_insert_char(buffer, more_text[i]);
    }
    
    const char* final_text = "Linux compatibility achieved!\n";
    for (int i = 0; final_text[i] != '\0'; i++) {
        buffer_insert_char(buffer, final_text[i]);
    }
    
    // Display the buffer
    buffer_display(buffer);
    
    printf("Demo completed successfully!\n");
    printf("Buffer contains: %zu characters\n", buffer->size);
    
    // Clean up
    linux_free(buffer);
}

// Shell command wrapper
int cmd_nano(int argc, char* argv[]) {
    if (argc > 1) {
        printf("Opening file: %s\n", argv[1]);
    }
    nano_editor();
    return 0;
}
