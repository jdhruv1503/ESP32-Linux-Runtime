#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

// External file system functions
extern int ramfs_create(const char* filename);

int cmd_touch(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Usage: touch <filename>\n");
        return -1;
    }
    
    int fd = ramfs_create(argv[1]);
    if (fd < 0) {
        printf("touch: Cannot create file '%s'\n", argv[1]);
        return -1;
    }
    
    printf("Created file: %s\n", argv[1]);
    return 0;
}
