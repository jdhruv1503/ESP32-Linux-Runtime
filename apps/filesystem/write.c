#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

// External file system functions
extern int ramfs_create(const char* filename);
extern int ramfs_open(const char* filename);
extern int ramfs_write(int fd, const void* data, size_t size);
extern int ramfs_close(int fd);

int cmd_write(int argc, char* argv[]) {
    if (argc < 3) {
        printf("Usage: write <filename> <content>\n");
        return -1;
    }
    
    // Try to open existing file first
    int fd = ramfs_open(argv[1]);
    if (fd < 0) {
        // File doesn't exist, create it
        fd = ramfs_create(argv[1]);
        if (fd < 0) {
            printf("write: Cannot create file '%s'\n", argv[1]);
            return -1;
        }
    }
    
    // Join all arguments after filename
    char content[512] = "";
    for (int i = 2; i < argc; i++) {
        if (i > 2) strcat(content, " ");
        strcat(content, argv[i]);
    }
    
    int result = ramfs_write(fd, content, strlen(content));
    ramfs_close(fd);
    
    if (result < 0) {
        printf("write: Failed to write to file\n");
        return -1;
    }
    
    printf("Wrote %d bytes to %s\n", result, argv[1]);
    return 0;
}
