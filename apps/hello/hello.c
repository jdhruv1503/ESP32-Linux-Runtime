#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

int cmd_hello(int argc, char* argv[]) {
    printf("Hello, World!\n");
    printf("This is a simple Linux application running on ESP32C3!\n");
    printf("ESP32C3 Linux Runtime is working correctly.\n");
    
    if (argc > 1) {
        printf("Arguments received: ");
        for (int i = 1; i < argc; i++) {
            printf("%s ", argv[i]);
        }
        printf("\n");
    }
    
    return 0;
}