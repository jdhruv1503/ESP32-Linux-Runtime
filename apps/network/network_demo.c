#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// External network functions
extern int linux_socket(int domain, int type, int protocol);
extern int linux_bind(int sockfd, const char* addr, uint16_t port);
extern int linux_listen(int sockfd, int backlog);
extern int linux_accept(int sockfd);
extern int linux_send(int sockfd, const void* buf, size_t len, int flags);
extern int linux_recv(int sockfd, void* buf, size_t len, int flags);
extern int linux_close_socket(int sockfd);
extern void linux_netstat(void);

int cmd_network_demo(int argc, char* argv[]) {
    printf("=== Network Demo - Socket Programming ===\n\n");
    
    // Create a TCP socket
    printf("Creating TCP socket...\n");
    int server_fd = linux_socket(0, 1, 0); // AF_INET, SOCK_STREAM, 0
    if (server_fd < 0) {
        printf("Failed to create socket\n");
        return -1;
    }
    
    // Bind socket to port 8080
    printf("Binding socket to port 8080...\n");
    if (linux_bind(server_fd, "0.0.0.0", 8080) < 0) {
        printf("Failed to bind socket\n");
        linux_close_socket(server_fd);
        return -1;
    }
    
    // Start listening
    printf("Starting to listen for connections...\n");
    if (linux_listen(server_fd, 5) < 0) {
        printf("Failed to listen on socket\n");
        linux_close_socket(server_fd);
        return -1;
    }
    
    // Show network status
    printf("\nNetwork status after setup:\n");
    linux_netstat();
    
    // Simulate accepting a connection
    printf("\nWaiting for connection...\n");
    vTaskDelay(1000 / portTICK_PERIOD_MS);
    
    int client_fd = linux_accept(server_fd);
    if (client_fd < 0) {
        printf("Failed to accept connection\n");
        linux_close_socket(server_fd);
        return -1;
    }
    
    printf("Connection accepted! Client fd: %d\n", client_fd);
    
    // Show network status after connection
    printf("\nNetwork status after connection:\n");
    linux_netstat();
    
    // Send data to client
    printf("\nSending data to client...\n");
    const char* message = "Hello from ESP32C3 Linux Runtime!";
    int sent = linux_send(client_fd, message, strlen(message), 0);
    if (sent < 0) {
        printf("Failed to send data\n");
    } else {
        printf("Sent %d bytes to client\n", sent);
    }
    
    // Receive data from client
    printf("\nReceiving data from client...\n");
    char buffer[256];
    int received = linux_recv(client_fd, buffer, sizeof(buffer) - 1, 0);
    if (received < 0) {
        printf("Failed to receive data\n");
    } else {
        buffer[received] = '\0';
        printf("Received %d bytes from client: %s\n", received, buffer);
    }
    
    // Close connections
    printf("\nClosing connections...\n");
    linux_close_socket(client_fd);
    linux_close_socket(server_fd);
    
    // Show final network status
    printf("\nFinal network status:\n");
    linux_netstat();
    
    printf("\n=== Network Demo Complete ===\n");
    return 0;
}

int cmd_netstat(int argc, char* argv[]) {
    printf("Network Connections:\n");
    linux_netstat();
    return 0;
}

// Simple HTTP server demo
int cmd_http_server(int argc, char* argv[]) {
    printf("=== HTTP Server Demo ===\n\n");
    
    // Create server socket
    int server_fd = linux_socket(0, 1, 0);
    if (server_fd < 0) {
        printf("Failed to create server socket\n");
        return -1;
    }
    
    // Bind to port 80
    if (linux_bind(server_fd, "0.0.0.0", 80) < 0) {
        printf("Failed to bind to port 80\n");
        linux_close_socket(server_fd);
        return -1;
    }
    
    // Start listening
    if (linux_listen(server_fd, 10) < 0) {
        printf("Failed to listen on port 80\n");
        linux_close_socket(server_fd);
        return -1;
    }
    
    printf("HTTP Server started on port 80\n");
    printf("Waiting for HTTP requests...\n");
    
    // Simulate handling requests
    for (int i = 0; i < 3; i++) {
        vTaskDelay(500 / portTICK_PERIOD_MS);
        
        int client_fd = linux_accept(server_fd);
        if (client_fd >= 0) {
            printf("HTTP Request #%d received\n", i + 1);
            
            // Simulate receiving HTTP request
            char request[512];
            int req_len = linux_recv(client_fd, request, sizeof(request) - 1, 0);
            if (req_len > 0) {
                request[req_len] = '\0';
                printf("Request: %s\n", request);
            }
            
            // Send HTTP response
            const char* response = 
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: text/html\r\n"
                "Content-Length: 45\r\n"
                "\r\n"
                "<h1>Hello from ESP32C3 Linux Runtime!</h1>";
            
            int resp_len = linux_send(client_fd, response, strlen(response), 0);
            printf("Sent HTTP response (%d bytes)\n", resp_len);
            
            linux_close_socket(client_fd);
        }
    }
    
    linux_close_socket(server_fd);
    printf("\nHTTP Server demo complete\n");
    return 0;
}
