#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_http_server.h"
#include "nvs_flash.h"
#include "esp_netif.h"

static const char *TAG = "HTTP_SERVER";
static httpd_handle_t server = NULL;

// HTTP GET handler for root
static esp_err_t root_get_handler(httpd_req_t *req) {
    const char* resp_str = 
        "<!DOCTYPE html>"
        "<html><head><title>ESP32C3 Linux Runtime</title></head>"
        "<body style='font-family: Arial, sans-serif; margin: 40px;'>"
        "<h1>🚀 ESP32C3 Linux Runtime Server</h1>"
        "<h2>System Status</h2>"
        "<p><strong>Status:</strong> <span style='color: green;'>Online</span></p>"
        "<p><strong>Platform:</strong> ESP32C3 with Linux Runtime</p>"
        "<p><strong>FreeRTOS:</strong> Running</p>"
        "<h2>Available Endpoints</h2>"
        "<ul>"
        "<li><a href='/status'>/status</a> - System status</li>"
        "<li><a href='/files'>/files</a> - File system</li>"
        "<li><a href='/processes'>/processes</a> - Process list</li>"
        "<li><a href='/memory'>/memory</a> - Memory info</li>"
        "<li><a href='/shell'>/shell</a> - Shell commands</li>"
        "</ul>"
        "<h2>Linux Runtime Features</h2>"
        "<ul>"
        "<li>✅ 16 Linux-compatible system calls</li>"
        "<li>✅ Process management (fork/exec)</li>"
        "<li>✅ RAM-based file system</li>"
        "<li>✅ Network socket programming</li>"
        "<li>✅ Interactive shell interface</li>"
        "<li>✅ Memory management</li>"
        "</ul>"
        "<p><em>This server is running on ESP32C3 with a custom Linux runtime!</em></p>"
        "</body></html>";
    
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

// HTTP GET handler for status
static esp_err_t status_get_handler(httpd_req_t *req) {
    extern size_t get_free_memory(void);
    size_t free_mem = get_free_memory();
    
    char resp_str[1024];
    snprintf(resp_str, sizeof(resp_str),
        "<!DOCTYPE html>"
        "<html><head><title>System Status</title></head>"
        "<body style='font-family: Arial, sans-serif; margin: 40px;'>"
        "<h1>System Status</h1>"
        "<h2>Memory Information</h2>"
        "<p><strong>Free Memory:</strong> %zu bytes</p>"
        "<p><strong>Used Memory:</strong> %zu bytes</p>"
        "<p><strong>Total Memory:</strong> 32768 bytes</p>"
        "<h2>System Information</h2>"
        "<p><strong>Uptime:</strong> %lld seconds</p>"
        "<p><strong>FreeRTOS Version:</strong> %s</p>"
        "<p><strong>ESP-IDF Version:</strong> %s</p>"
        "<p><a href='/'>← Back to Home</a></p>"
        "</body></html>",
        free_mem,
        32768 - free_mem,
        esp_timer_get_time() / 1000000,
        tskKERNEL_VERSION_NUMBER,
        esp_get_idf_version()
    );
    
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

// HTTP GET handler for files
static esp_err_t files_get_handler(httpd_req_t *req) {
    extern int ramfs_list_files(void);
    extern const char* ramfs_get_file_name(int index);
    extern size_t ramfs_get_file_size(int index);
    
    char resp_str[2048];
    strcpy(resp_str,
        "<!DOCTYPE html>"
        "<html><head><title>File System</title></head>"
        "<body style='font-family: Arial, sans-serif; margin: 40px;'>"
        "<h1>File System (RAMFS)</h1>"
        "<table border='1' style='border-collapse: collapse; width: 100%%;'>"
        "<tr><th>Filename</th><th>Size (bytes)</th></tr>"
    );
    
    int file_count = ramfs_list_files();
    for (int i = 0; i < file_count; i++) {
        const char* filename = ramfs_get_file_name(i);
        size_t filesize = ramfs_get_file_size(i);
        char row[256];
        snprintf(row, sizeof(row), "<tr><td>%s</td><td>%zu</td></tr>", filename, filesize);
        strcat(resp_str, row);
    }
    
    strcat(resp_str,
        "</table>"
        "<p><a href='/'>← Back to Home</a></p>"
        "</body></html>"
    );
    
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

// HTTP GET handler for processes
static esp_err_t processes_get_handler(httpd_req_t *req) {
    extern void linux_ps(void);
    
    char resp_str[1024];
    strcpy(resp_str,
        "<!DOCTYPE html>"
        "<html><head><title>Process List</title></head>"
        "<body style='font-family: Arial, sans-serif; margin: 40px;'>"
        "<h1>Process List</h1>"
        "<p><strong>Note:</strong> Process information is available via shell command 'ps'</p>"
        "<p>This demonstrates the Linux-compatible process management system.</p>"
        "<h2>Process Management Features</h2>"
        "<ul>"
        "<li>✅ Fork/exec functionality</li>"
        "<li>✅ Process ID management</li>"
        "<li>✅ Process waiting and exit codes</li>"
        "<li>✅ FreeRTOS task abstraction</li>"
        "</ul>"
        "<p><a href='/'>← Back to Home</a></p>"
        "</body></html>"
    );
    
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

// HTTP GET handler for memory
static esp_err_t memory_get_handler(httpd_req_t *req) {
    extern size_t get_free_memory(void);
    size_t free_mem = get_free_memory();
    
    char resp_str[1024];
    snprintf(resp_str, sizeof(resp_str),
        "<!DOCTYPE html>"
        "<html><head><title>Memory Information</title></head>"
        "<body style='font-family: Arial, sans-serif; margin: 40px;'>"
        "<h1>Memory Information</h1>"
        "<h2>Heap Allocator</h2>"
        "<p><strong>Free Memory:</strong> %zu bytes</p>"
        "<p><strong>Used Memory:</strong> %zu bytes</p>"
        "<p><strong>Total Memory:</strong> 32768 bytes</p>"
        "<p><strong>Utilization:</strong> %.1f%%</p>"
        "<h2>Memory Management Features</h2>"
        "<ul>"
        "<li>✅ Custom heap allocator</li>"
        "<li>✅ malloc/free implementation</li>"
        "<li>✅ Memory fragmentation handling</li>"
        "<li>✅ Linux-compatible interface</li>"
        "</ul>"
        "<p><a href='/'>← Back to Home</a></p>"
        "</body></html>",
        free_mem,
        32768 - free_mem,
        ((32768 - free_mem) * 100.0) / 32768
    );
    
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

// HTTP GET handler for shell
static esp_err_t shell_get_handler(httpd_req_t *req) {
    char resp_str[2048];
    strcpy(resp_str,
        "<!DOCTYPE html>"
        "<html><head><title>Shell Interface</title></head>"
        "<body style='font-family: Arial, sans-serif; margin: 40px;'>"
        "<h1>Shell Interface</h1>"
        "<p><strong>Note:</strong> Interactive shell is available via UART serial connection.</p>"
        "<h2>Available Commands</h2>"
        "<ul>"
        "<li><code>ls</code> - List directory contents</li>"
        "<li><code>cat</code> - Display file contents</li>"
        "<li><code>echo</code> - Echo arguments</li>"
        "<li><code>help</code> - Show available commands</li>"
        "<li><code>nano</code> - Text editor</li>"
        "<li><code>meminfo</code> - Show memory information</li>"
        "<li><code>clear</code> - Clear screen</li>"
        "<li><code>touch</code> - Create empty file</li>"
        "<li><code>write</code> - Write content to file</li>"
        "<li><code>edit</code> - Edit file with content</li>"
        "<li><code>calc</code> - Simple calculator</li>"
        "<li><code>hello</code> - Hello world application</li>"
        "<li><code>test</code> - Test Linux syscalls</li>"
        "<li><code>fork</code> - Fork demo - process management</li>"
        "<li><code>ps</code> - List running processes</li>"
        "<li><code>net</code> - Network demo - socket programming</li>"
        "<li><code>netstat</code> - Show network connections</li>"
        "<li><code>http</code> - HTTP server demo</li>"
        "</ul>"
        "<p><a href='/'>← Back to Home</a></p>"
        "</body></html>"
    );
    
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

// Start HTTP server
esp_err_t start_http_server(void) {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;
    config.max_open_sockets = 7;
    config.max_resp_headers = 8;
    config.max_uri_handlers = 8;
    config.stack_size = 8192;

    // Start the httpd server
    ESP_LOGI(TAG, "Starting server on port: '%d'", config.server_port);
    if (httpd_start(&server, &config) == ESP_OK) {
        // Set URI handlers
        httpd_uri_t root_uri = {
            .uri       = "/",
            .method    = HTTP_GET,
            .handler   = root_get_handler,
            .user_ctx  = NULL
        };
        httpd_register_uri_handler(server, &root_uri);

        httpd_uri_t status_uri = {
            .uri       = "/status",
            .method    = HTTP_GET,
            .handler   = status_get_handler,
            .user_ctx  = NULL
        };
        httpd_register_uri_handler(server, &status_uri);

        httpd_uri_t files_uri = {
            .uri       = "/files",
            .method    = HTTP_GET,
            .handler   = files_get_handler,
            .user_ctx  = NULL
        };
        httpd_register_uri_handler(server, &files_uri);

        httpd_uri_t processes_uri = {
            .uri       = "/processes",
            .method    = HTTP_GET,
            .handler   = processes_get_handler,
            .user_ctx  = NULL
        };
        httpd_register_uri_handler(server, &processes_uri);

        httpd_uri_t memory_uri = {
            .uri       = "/memory",
            .method    = HTTP_GET,
            .handler   = memory_get_handler,
            .user_ctx  = NULL
        };
        httpd_register_uri_handler(server, &memory_uri);

        httpd_uri_t shell_uri = {
            .uri       = "/shell",
            .method    = HTTP_GET,
            .handler   = shell_get_handler,
            .user_ctx  = NULL
        };
        httpd_register_uri_handler(server, &shell_uri);

        ESP_LOGI(TAG, "HTTP server started successfully");
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Error starting server!");
    return ESP_FAIL;
}

// Stop HTTP server
void stop_http_server(void) {
    if (server) {
        httpd_stop(server);
        server = NULL;
        ESP_LOGI(TAG, "HTTP server stopped");
    }
}
