#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"

#define MAX_SOCKETS 8
#define MAX_CONNECTIONS 4

typedef enum {
    SOCKET_TYPE_TCP = 1,
    SOCKET_TYPE_UDP = 2
} socket_type_t;

typedef enum {
    SOCKET_STATE_CLOSED = 0,
    SOCKET_STATE_LISTENING = 1,
    SOCKET_STATE_CONNECTED = 2,
    SOCKET_STATE_BOUND = 3
} socket_state_t;

typedef struct {
    int fd;
    socket_type_t type;
    socket_state_t state;
    uint32_t local_ip;
    uint16_t local_port;
    uint32_t remote_ip;
    uint16_t remote_port;
    char buffer[1024];
    size_t buffer_size;
    int in_use;
} socket_t;

static socket_t sockets[MAX_SOCKETS];
static int next_fd = 3; // Start from 3 (0,1,2 are stdin,stdout,stderr)
static int socket_count = 0;

// Network initialization
void network_init(void) {
    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Initialize TCP/IP stack
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    
    // Initialize WiFi
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    
    // Set up WiFi Access Point
    esp_netif_create_default_wifi_ap();
    
    // Configure WiFi as Access Point
    wifi_config_t wifi_config = {
        .ap = {
            .ssid = "ESP32C3-Linux",
            .ssid_len = strlen("ESP32C3-Linux"),
            .channel = 1,
            .password = "linux123",
            .max_connection = 4,
            .authmode = WIFI_AUTH_WPA_WPA2_PSK
        },
    };
    
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
    
    // Initialize sockets
    memset(sockets, 0, sizeof(sockets));
    socket_count = 0;
    
    printf("Network stack initialized\n");
    printf("WiFi AP started: SSID='ESP32C3-Linux', Password='linux123'\n");
}

// Create a socket
int linux_socket(int domain, int type, int protocol) {
    if (socket_count >= MAX_SOCKETS) {
        printf("socket: Maximum number of sockets reached\n");
        return -1;
    }
    
    // Find free socket
    int slot = -1;
    for (int i = 0; i < MAX_SOCKETS; i++) {
        if (!sockets[i].in_use) {
            slot = i;
            break;
        }
    }
    
    if (slot == -1) {
        printf("socket: No free socket slots\n");
        return -1;
    }
    
    // Initialize socket
    sockets[slot].fd = next_fd++;
    sockets[slot].type = (type == 1) ? SOCKET_TYPE_TCP : SOCKET_TYPE_UDP;
    sockets[slot].state = SOCKET_STATE_CLOSED;
    sockets[slot].local_ip = 0;
    sockets[slot].local_port = 0;
    sockets[slot].remote_ip = 0;
    sockets[slot].remote_port = 0;
    sockets[slot].buffer_size = 0;
    sockets[slot].in_use = 1;
    socket_count++;
    
    printf("socket: Created socket fd=%d type=%s\n", 
           sockets[slot].fd, 
           sockets[slot].type == SOCKET_TYPE_TCP ? "TCP" : "UDP");
    
    return sockets[slot].fd;
}

// Bind socket to address
int linux_bind(int sockfd, const char* addr, uint16_t port) {
    // Find socket
    int slot = -1;
    for (int i = 0; i < MAX_SOCKETS; i++) {
        if (sockets[i].fd == sockfd && sockets[i].in_use) {
            slot = i;
            break;
        }
    }
    
    if (slot == -1) {
        printf("bind: Socket %d not found\n", sockfd);
        return -1;
    }
    
    // Bind socket
    sockets[slot].local_ip = 0xC0A80001; // 192.168.0.1 (simplified)
    sockets[slot].local_port = port;
    sockets[slot].state = SOCKET_STATE_BOUND;
    
    printf("bind: Socket %d bound to %s:%d\n", sockfd, addr, port);
    return 0;
}

// Listen for connections
int linux_listen(int sockfd, int backlog) {
    // Find socket
    int slot = -1;
    for (int i = 0; i < MAX_SOCKETS; i++) {
        if (sockets[i].fd == sockfd && sockets[i].in_use) {
            slot = i;
            break;
        }
    }
    
    if (slot == -1) {
        printf("listen: Socket %d not found\n", sockfd);
        return -1;
    }
    
    if (sockets[slot].type != SOCKET_TYPE_TCP) {
        printf("listen: Socket %d is not TCP\n", sockfd);
        return -1;
    }
    
    sockets[slot].state = SOCKET_STATE_LISTENING;
    printf("listen: Socket %d listening on port %d (backlog=%d)\n", 
           sockfd, sockets[slot].local_port, backlog);
    
    return 0;
}

// Accept connection
int linux_accept(int sockfd) {
    // Find socket
    int slot = -1;
    for (int i = 0; i < MAX_SOCKETS; i++) {
        if (sockets[i].fd == sockfd && sockets[i].in_use) {
            slot = i;
            break;
        }
    }
    
    if (slot == -1) {
        printf("accept: Socket %d not found\n", sockfd);
        return -1;
    }
    
    if (sockets[slot].state != SOCKET_STATE_LISTENING) {
        printf("accept: Socket %d is not listening\n", sockfd);
        return -1;
    }
    
    // Create new socket for connection
    int new_fd = linux_socket(0, 1, 0); // AF_INET, SOCK_STREAM, 0
    if (new_fd < 0) {
        return -1;
    }
    
    // Find the new socket and set it up
    for (int i = 0; i < MAX_SOCKETS; i++) {
        if (sockets[i].fd == new_fd) {
            sockets[i].state = SOCKET_STATE_CONNECTED;
            sockets[i].remote_ip = 0xC0A80002; // 192.168.0.2 (simplified)
            sockets[i].remote_port = 12345; // Random port
            break;
        }
    }
    
    printf("accept: Accepted connection on socket %d, new fd=%d\n", sockfd, new_fd);
    return new_fd;
}

// Send data
int linux_send(int sockfd, const void* buf, size_t len, int flags) {
    // Find socket
    int slot = -1;
    for (int i = 0; i < MAX_SOCKETS; i++) {
        if (sockets[i].fd == sockfd && sockets[i].in_use) {
            slot = i;
            break;
        }
    }
    
    if (slot == -1) {
        printf("send: Socket %d not found\n", sockfd);
        return -1;
    }
    
    if (sockets[slot].state != SOCKET_STATE_CONNECTED) {
        printf("send: Socket %d is not connected\n", sockfd);
        return -1;
    }
    
    // Simulate sending data
    printf("send: Sent %zu bytes on socket %d: %.*s\n", len, sockfd, (int)len, (char*)buf);
    return len;
}

// Receive data
int linux_recv(int sockfd, void* buf, size_t len, int flags) {
    // Find socket
    int slot = -1;
    for (int i = 0; i < MAX_SOCKETS; i++) {
        if (sockets[i].fd == sockfd && sockets[i].in_use) {
            slot = i;
            break;
        }
    }
    
    if (slot == -1) {
        printf("recv: Socket %d not found\n", sockfd);
        return -1;
    }
    
    if (sockets[slot].state != SOCKET_STATE_CONNECTED) {
        printf("recv: Socket %d is not connected\n", sockfd);
        return -1;
    }
    
    // Simulate receiving data
    const char* test_data = "Hello from network!";
    size_t data_len = strlen(test_data);
    size_t copy_len = (len < data_len) ? len : data_len;
    
    memcpy(buf, test_data, copy_len);
    printf("recv: Received %zu bytes on socket %d\n", copy_len, sockfd);
    
    return copy_len;
}

// Close socket
int linux_close_socket(int sockfd) {
    // Find socket
    int slot = -1;
    for (int i = 0; i < MAX_SOCKETS; i++) {
        if (sockets[i].fd == sockfd && sockets[i].in_use) {
            slot = i;
            break;
        }
    }
    
    if (slot == -1) {
        printf("close: Socket %d not found\n", sockfd);
        return -1;
    }
    
    sockets[slot].in_use = 0;
    sockets[slot].state = SOCKET_STATE_CLOSED;
    socket_count--;
    
    printf("close: Closed socket %d\n", sockfd);
    return 0;
}

// List all sockets
void linux_netstat(void) {
    printf("FD\tTYPE\tSTATE\t\tLOCAL\t\t\tREMOTE\n");
    printf("--\t----\t-----\t\t-----\t\t\t-------\n");
    
    for (int i = 0; i < MAX_SOCKETS; i++) {
        if (sockets[i].in_use) {
            const char* type_str = (sockets[i].type == SOCKET_TYPE_TCP) ? "TCP" : "UDP";
            const char* state_str = "UNKNOWN";
            
            switch (sockets[i].state) {
                case SOCKET_STATE_CLOSED: state_str = "CLOSED"; break;
                case SOCKET_STATE_LISTENING: state_str = "LISTENING"; break;
                case SOCKET_STATE_CONNECTED: state_str = "CONNECTED"; break;
                case SOCKET_STATE_BOUND: state_str = "BOUND"; break;
            }
            
            printf("%d\t%s\t%s\t\t%lu:%d\t\t\t%lu:%d\n",
                   sockets[i].fd,
                   type_str,
                   state_str,
                   (unsigned long)sockets[i].local_ip,
                   sockets[i].local_port,
                   (unsigned long)sockets[i].remote_ip,
                   sockets[i].remote_port);
        }
    }
}
