#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

// External file system functions
extern int ramfs_list_files(void);
extern const char* ramfs_get_file_name(int index);
extern size_t ramfs_get_file_size(int index);

int cmd_ls(int argc, char* argv[]) {
    printf("Directory listing:\n");
    
    int file_count = ramfs_list_files();
    if (file_count == 0) {
        printf("  (empty directory)\n");
        return 0;
    }
    
    for (int i = 0; i < file_count; i++) {
        const char* name = ramfs_get_file_name(i);
        size_t size = ramfs_get_file_size(i);
        printf("  %-20s %zu bytes\n", name, size);
    }
    
    return 0;
}
