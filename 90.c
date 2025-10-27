源主机：#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <pthread.h>

#define DEST_IP "192.168.2.2"    // 目的主机IP
#define DEST_PORT 12345          // 目的主机端口
#define LOCAL_PORT 12346         // 源主机的监听端口

int sockfd;

/**
 * 接收线程函数 - 用于接收回复消息
 */
void* receive_thread(void* arg) {
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    char buffer[1024];
    
    while (1) {
        int recv_len = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0, 
                               (struct sockaddr *)&client_addr, &addr_len);
        if (recv_len < 0) {
            perror("Recvfrom failed");
            continue;
        }
        
        buffer[recv_len] = '\0';
        printf("\n[Reply from %s:%d]: %s\n", 
               inet_ntoa(client_addr.sin_addr), 
               ntohs(client_addr.sin_port), 
               buffer);
        printf("Enter message (or 'quit' to exit): ");
        fflush(stdout);
    }
    return NULL;
}

int main() {
    struct sockaddr_in dest_addr, local_addr;
    pthread_t recv_tid;
    char message[1024];
    
    // 创建 UDP 套接字
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Socket creation failed");
        return 1;
    }
    
    // 绑定本地端口用于接收回复
    memset(&local_addr, 0, sizeof(local_addr));
    local_addr.sin_family = AF_INET;
    local_addr.sin_addr.s_addr = INADDR_ANY;
    local_addr.sin_port = htons(LOCAL_PORT);
    
    if (bind(sockfd, (struct sockaddr *)&local_addr, sizeof(local_addr)) < 0) {
        perror("Bind failed");
        close(sockfd);
        return 1;
    }
    
    // 设置目的地址
    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(DEST_PORT);
    inet_pton(AF_INET, DEST_IP, &dest_addr.sin_addr);
    
    // 创建接收线程
    if (pthread_create(&recv_tid, NULL, receive_thread, NULL) != 0) {
        perror("Thread creation failed");
        close(sockfd);
        return 1;
    }
    
    printf("Source Host (192.168.1.2) started.\n");
    printf("Destination: %s:%d\n", DEST_IP, DEST_PORT);
    printf("Local port: %d (for receiving replies)\n", LOCAL_PORT);
    printf("Type messages to send:\n");
    
    // 主线程用于发送消息
    while (1) {
        printf("Enter message (or 'quit' to exit): ");
        fflush(stdout);
        
        if (fgets(message, sizeof(message), stdin) == NULL) {
            break;
        }
        
        // 去除换行符
        message[strcspn(message, "\n")] = 0;
        
        // 检查退出条件
        if (strcmp(message, "quit") == 0) {
            break;
        }
        
        // 跳过空消息
        if (strlen(message) == 0) {
            continue;
        }
        
        // 发送数据包
        if (sendto(sockfd, message, strlen(message), 0, 
                  (struct sockaddr *)&dest_addr, sizeof(dest_addr)) < 0) {
            perror("Sendto failed");
            continue;
        }
        
        printf("Message sent to %s:%d\n", DEST_IP, DEST_PORT);
    }
    
    close(sockfd);
    printf("Program terminated.\n");
    return 0;
}


目的主机：
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <pthread.h>

#define PORT 12345               // 监听端口
#define SOURCE_IP "192.168.1.2" // 源主机IP
#define REPLY_PORT 12346        // 源主机的监听端口

int sockfd;

/**
 * 接收线程函数
 */
void* receive_thread(void* arg) {
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    char buffer[1024];
    
    while (1) {
        int recv_len = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0, 
                               (struct sockaddr *)&client_addr, &addr_len);
        if (recv_len < 0) {
            perror("Recvfrom failed");
            continue;
        }
        
        buffer[recv_len] = '\0';
        printf("\n[Message from %s:%d]: %s\n", 
               inet_ntoa(client_addr.sin_addr), 
               ntohs(client_addr.sin_port), 
               buffer);
        printf("Enter reply (or 'quit' to exit): ");
        fflush(stdout);
    }
    return NULL;
}

int main() {
    struct sockaddr_in server_addr, dest_addr;
    pthread_t recv_tid;
    char reply[1024];
    
    // 创建 UDP 套接字
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Socket creation failed");
        return 1;
    }
    
    // 绑定套接字到端口
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);
    
    if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        close(sockfd);
        return 1;
    }
    
    // 设置回复的目的地址（源主机）
    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(REPLY_PORT);
    inet_pton(AF_INET, SOURCE_IP, &dest_addr.sin_addr);
    
    // 创建接收线程
    if (pthread_create(&recv_tid, NULL, receive_thread, NULL) != 0) {
        perror("Thread creation failed");
        close(sockfd);
        return 1;
    }
    
    printf("Destination Host (192.168.2.2) started.\n");
    printf("Listening on port: %d\n", PORT);
    printf("Reply to: %s:%d\n", SOURCE_IP, REPLY_PORT);
    printf("Waiting for messages...\n");
    
    // 主线程用于发送回复
    while (1) {
        printf("Enter reply (or 'quit' to exit): ");
        fflush(stdout);
        
        if (fgets(reply, sizeof(reply), stdin) == NULL) {
            break;
        }
        
        // 去除换行符
        reply[strcspn(reply, "\n")] = 0;
        
        // 检查退出条件
        if (strcmp(reply, "quit") == 0) {
            break;
        }
        
        // 跳过空消息
        if (strlen(reply) == 0) {
            continue;
        }
        
        // 发送回复
        if (sendto(sockfd, reply, strlen(reply), 0, 
                  (struct sockaddr *)&dest_addr, sizeof(dest_addr)) < 0) {
            perror("Sendto failed");
            continue;
        }
        
        printf("Reply sent to %s:%d\n", SOURCE_IP, REPLY_PORT);
    }
    
    close(sockfd);
    printf("Program terminated.\n");
    return 0;
}