#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define MAX_FILES 32
#define MAX_FILE_SIZE 2048

typedef struct {
    char name[32];
    uint8_t* data;
    size_t size;
    size_t position;  // Current read/write position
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
        files[i].size = 0;
        files[i].position = 0;
        files[i].in_use = 0;
    }
    
    fs_initialized = 1;
}

int ramfs_create(const char* filename) {
    if (!fs_initialized) ramfs_init();
    
    for (int i = 0; i < MAX_FILES; i++) {
        if (!files[i].in_use) {
            strncpy(files[i].name, filename, sizeof(files[i].name) - 1);
            files[i].size = 0;
            files[i].position = 0;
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
    
    if (files[fd].position + size > MAX_FILE_SIZE) {
        return -1; // File too large
    }
    
    memcpy(files[fd].data + files[fd].position, data, size);
    files[fd].position += size;
    
    // Update file size if we wrote past the end
    if (files[fd].position > files[fd].size) {
        files[fd].size = files[fd].position;
    }
    
    return size;
}

int ramfs_read(int fd, void* data, size_t size) {
    if (fd < 0 || fd >= MAX_FILES || !files[fd].in_use) {
        return -1;
    }
    
    // Check if we're at the end of the file
    if (files[fd].position >= files[fd].size) {
        return 0; // EOF
    }
    
    // Calculate how many bytes we can read
    size_t remaining = files[fd].size - files[fd].position;
    size_t bytes_to_read = (size > remaining) ? remaining : size;
    
    memcpy(data, files[fd].data + files[fd].position, bytes_to_read);
    files[fd].position += bytes_to_read;
    
    return bytes_to_read;
}

int ramfs_close(int fd) {
    if (fd < 0 || fd >= MAX_FILES || !files[fd].in_use) {
        return -1;
    }
    
    // Reset position for next open
    files[fd].position = 0;
    return 0;
}

int ramfs_seek(int fd, size_t position) {
    if (fd < 0 || fd >= MAX_FILES || !files[fd].in_use) {
        return -1;
    }
    
    if (position > files[fd].size) {
        return -1; // Position beyond file size
    }
    
    files[fd].position = position;
    return 0;
}

int ramfs_list_files(void) {
    if (!fs_initialized) ramfs_init();
    
    int count = 0;
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].in_use) {
            count++;
        }
    }
    return count;
}

const char* ramfs_get_file_name(int index) {
    if (!fs_initialized) ramfs_init();
    
    int count = 0;
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].in_use) {
            if (count == index) {
                return files[i].name;
            }
            count++;
        }
    }
    return NULL;
}

size_t ramfs_get_file_size(int index) {
    if (!fs_initialized) ramfs_init();
    
    int count = 0;
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].in_use) {
            if (count == index) {
                return files[i].size;
            }
            count++;
        }
    }
    return 0;
}
