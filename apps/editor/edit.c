#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

// External file system functions
extern int ramfs_create(const char* filename);
extern int ramfs_write(int fd, const void* data, size_t size);
extern int ramfs_close(int fd);

int cmd_edit(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Usage: edit <filename>\n");
        return -1;
    }
    
    printf("Simple Text Editor for %s\n", argv[1]);
    printf("Type your content (end with 'END' on a new line):\n");
    
    char content[1024] = "";
    char line[128];
    int total_size = 0;
    
    // Simple line-by-line input simulation
    const char* demo_lines[] = {
        "This is a file created with the edit command.\n",
        "ESP32C3 Linux Runtime supports file editing!\n",
        "You can create and modify files dynamically.\n",
        "END"
    };
    
    for (int i = 0; i < 4; i++) {
        strcpy(line, demo_lines[i]);
        printf("> %s", line);
        
        if (strcmp(line, "END\n") == 0) {
            break;
        }
        
        if (total_size + strlen(line) < sizeof(content)) {
            strcat(content, line);
            total_size += strlen(line);
        }
    }
    
    // Create and write the file
    int fd = ramfs_create(argv[1]);
    if (fd < 0) {
        printf("edit: Cannot create file '%s'\n", argv[1]);
        return -1;
    }
    
    int result = ramfs_write(fd, content, total_size);
    ramfs_close(fd);
    
    if (result < 0) {
        printf("edit: Failed to write file\n");
        return -1;
    }
    
    printf("File '%s' saved successfully (%d bytes)\n", argv[1], result);
    return 0;
}
