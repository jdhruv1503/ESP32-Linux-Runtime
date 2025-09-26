#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// External functions
extern esp_err_t start_http_server(void);
extern void wifi_setup(void);

int cmd_web_server(int argc, char* argv[]) {
    printf("=== Web Server Demo - Real HTTP Server ===\n\n");
    
    printf("WiFi is already initialized in main.c\n");
    
    printf("Starting HTTP server...\n");
    esp_err_t ret = start_http_server();
    
    if (ret == ESP_OK) {
        printf("✅ HTTP server started successfully!\n");
        printf("\n📱 Access the server from your phone:\n");
        printf("1. Connect to WiFi: 'ESP32C3-Linux'\n");
        printf("2. Password: 'linux123'\n");
        printf("3. Open browser and go to: http://192.168.4.1\n");
        printf("\n🌐 Available endpoints:\n");
        printf("   • http://192.168.4.1/         - Main page\n");
        printf("   • http://192.168.4.1/status   - System status\n");
        printf("   • http://192.168.4.1/files    - File system\n");
        printf("   • http://192.168.4.1/processes - Process list\n");
        printf("   • http://192.168.4.1/memory   - Memory info\n");
        printf("   • http://192.168.4.1/shell    - Shell commands\n");
        printf("\n🔄 Server is running in background...\n");
        printf("Press Ctrl+C to stop monitoring (server continues running)\n");
        
        // Keep the server running
        while (1) {
            vTaskDelay(10000 / portTICK_PERIOD_MS);
            printf("Server status: Running (uptime: %lld seconds)\n", 
                   esp_timer_get_time() / 1000000);
        }
    } else {
        printf("❌ Failed to start HTTP server\n");
        return -1;
    }
    
    return 0;
}
