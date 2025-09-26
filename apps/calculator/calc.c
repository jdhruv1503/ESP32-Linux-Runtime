#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

int cmd_calc(int argc, char* argv[]) {
    if (argc < 4) {
        printf("Usage: calc <num1> <operation> <num2>\n");
        printf("Operations: +, -, *, /\n");
        return -1;
    }
    
    int num1 = 0;
    int num2 = 0;
    char op = argv[2][0];
    
    // Simple string to number conversion
    for (int i = 0; argv[1][i] != '\0'; i++) {
        if (argv[1][i] >= '0' && argv[1][i] <= '9') {
            num1 = num1 * 10 + (argv[1][i] - '0');
        }
    }
    
    for (int i = 0; argv[3][i] != '\0'; i++) {
        if (argv[3][i] >= '0' && argv[3][i] <= '9') {
            num2 = num2 * 10 + (argv[3][i] - '0');
        }
    }
    
    int result = 0;
    switch (op) {
        case '+':
            result = num1 + num2;
            break;
        case '-':
            result = num1 - num2;
            break;
        case '*':
            result = num1 * num2;
            break;
        case '/':
            if (num2 == 0) {
                printf("Error: Division by zero\n");
                return -1;
            }
            result = num1 / num2;
            break;
        default:
            printf("Error: Invalid operation '%c'\n", op);
            return -1;
    }
    
    printf("%d %c %d = %d\n", num1, op, num2, result);
    return 0;
}
