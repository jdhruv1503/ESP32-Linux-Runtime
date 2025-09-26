#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

// External file system functions
extern int ramfs_open(const char* filename);
extern int ramfs_read(int fd, void* data, size_t size);
extern int ramfs_close(int fd);

int cmd_cat(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Usage: cat <filename>\n");
        return -1;
    }
    
    int fd = ramfs_open(argv[1]);
    if (fd < 0) {
        printf("cat: %s: No such file or directory\n", argv[1]);
        return -1;
    }
    
    char buffer[256];
    int bytes_read;
    
    while ((bytes_read = ramfs_read(fd, buffer, sizeof(buffer) - 1)) > 0) {
        buffer[bytes_read] = '\0';
        printf("%s", buffer);
    }
    
    ramfs_close(fd);
    return 0;
}
