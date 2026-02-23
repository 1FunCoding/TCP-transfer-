/* 
* Name: Qi (Jerry) Wang
* Date: October 9, 2024
* Title: Lab3 - Part 4
* Description: This program implements a concurrent TCP/IP server in C 
* that accepts multiple client connections for file transfer. When a client 
* connects, the server spawns a new thread to handle the file transfer for 
* that client. The server continues listening for additional client connections 
* while each thread handles a separate file transfer process concurrently.
*/


//COEN 146L : Lab3, step 4: concurrent TCP server that accepts and responds to multiple client connection requests, each requesting a file transfer
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <string.h>   // For memset, strcpy, etc.
#include <errno.h>

// Define buffer size for file transfer
#define BUF_SIZE 1024

// Declare socket file descriptor
int sockfd;

// Declare server address to bind for receiving messages
struct sockaddr_in servAddr;

// Structure to pass client information to thread function
struct client_info {
    int connfd;
    struct sockaddr_in clienAddr;
};

// Connection handler (thread function) for servicing client requests for file transfer
void* connectionHandler(void* sock) {
    // Declare buffer holding the name of the file from client
    char filename[256];
    char sendBuf[BUF_SIZE];
    struct client_info *cinfo = (struct client_info *) sock;
    int connfd = cinfo->connfd;
    struct sockaddr_in clienAddr = cinfo->clienAddr;
    free(cinfo); // Free the memory allocated for client_info

    // Connection established, server begins to read and write to the connecting client
    printf("Connection Established with client IP: %s and Port: %d\n", inet_ntoa(clienAddr.sin_addr), ntohs(clienAddr.sin_port));

    // Receive name of the file from the client
    memset(filename, 0, sizeof(filename));
    int n = read(connfd, filename, sizeof(filename) - 1);
    if (n < 0) {
        perror("Error reading filename from client");
        close(connfd);
        pthread_exit(0);
    }
    filename[n] = '\0';
    printf("Client requested file: %s\n", filename);

    // Open file and send to client
    FILE *fp = fopen(filename, "rb");
    if (fp == NULL) {
        perror("Error opening file");
        close(connfd);
        pthread_exit(0);
    }

    // Introduce delay to simulate longer transfer (for demo purposes)
    sleep(2);

    // Read file and send to connection descriptor
    int bytes_read;
    while ((bytes_read = fread(sendBuf, 1, sizeof(sendBuf), fp)) > 0) {
        int bytes_sent = write(connfd, sendBuf, bytes_read);
        if (bytes_sent < 0) {
            perror("Error sending file to client");
            fclose(fp);
            close(connfd);
            pthread_exit(0);
        }
    }

    printf("File transfer complete to client IP: %s and Port: %d\n", inet_ntoa(clienAddr.sin_addr), ntohs(clienAddr.sin_port));

    // Close file
    fclose(fp);

    // Close connection descriptor
    close(connfd);

    pthread_exit(0);
}

int main(int argc, char *argv[]) {
    // Get from the command line, server port number
    if (argc != 2) {
        printf("Usage: %s <port #> \n", argv[0]);
        exit(0);
    }

    // Open a TCP socket, if successful, returns a descriptor
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Failed to create socket");
        exit(1);
    }

    // Setup the server address to bind using socket addressing structure
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;          // IPv4
    servAddr.sin_addr.s_addr = INADDR_ANY;  // Accept connections from any IP address
    servAddr.sin_port = htons(atoi(argv[1])); // Port number from command line

    // Bind IP address and port for server endpoint socket
    if (bind(sockfd, (struct sockaddr*)&servAddr, sizeof(servAddr)) < 0) {
        perror("Failed to bind");
        close(sockfd);
        exit(1);
    }

    // Server listening to the socket endpoint, and can queue 5 client requests
    if (listen(sockfd, 5) < 0) {
        perror("Failed to listen");
        close(sockfd);
        exit(1);
    }
    printf("Server listening/waiting for client at port %s\n", argv[1]);

    while (1) {
        // Server accepts the connection and calls the connection handler
        struct sockaddr_in clienAddr;
        socklen_t clilen = sizeof(clienAddr);
        int connfd = accept(sockfd, (struct sockaddr*)&clienAddr, &clilen);
        if (connfd < 0) {
            perror("Failed to accept");
            continue;
        }

        // Allocate memory for client info to pass to thread
        struct client_info *cinfo = malloc(sizeof(struct client_info));
        if (cinfo == NULL) {
            perror("Failed to allocate memory for client_info");
            close(connfd);
            continue;
        }
        cinfo->connfd = connfd;
        cinfo->clienAddr = clienAddr;

        // Create a new thread to handle the client connection
        pthread_t tid;
        if (pthread_create(&tid, NULL, connectionHandler, (void*) cinfo) < 0) {
            perror("Unable to create a thread");
            free(cinfo);
            close(connfd);
            continue;
        }

        // Detach the thread to handle cleanup automatically
        pthread_detach(tid);
        printf("Thread has been created to service client request\n");
    }

    // Close socket descriptor
    close(sockfd);
    return 0;
}
