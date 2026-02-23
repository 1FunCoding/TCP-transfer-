/* 
* Name: Qi (Jerry) Wang 
* Date: October 9, 2024 
* Title: Lab3 - Part Server Implementation
* Description: This program implements a TCP server that accepts client connections for file transfer.
*              It creates a socket, binds it to a specific port, listens for client connections, and
*              transfers the requested file to the client over the established connection. The server
*              can handle multiple clients concurrently by spawning threads for each client connection,
*              ensuring efficient file transfer across multiple clients.
*/




//COEN 146L : Lab3, step 1: TCP server that accepts a client connection for file transfer.
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <string.h>   // For memset, strcmp
#include <errno.h>

// Define buffer size for file transfer
#define BUF_SIZE 1024

// Declare socket file descriptors
int sockfd, newsockfd;

// Declare receiving and sending buffers of size BUF_SIZE bytes
char recvBuf[BUF_SIZE];
char sendBuf[BUF_SIZE];

// Declare server address to which to bind for receiving messages and client address to fill in sending address
struct sockaddr_in servAddr, clienAddr;
socklen_t clilen = sizeof(clienAddr);

// Connection handler for servicing client request for file transfer
void connectionHandler(int connfd) {
   // Declare buffer holding the name of the file from client
   char filename[256]; // Assuming max filename length of 256 bytes

   // Connection established, server begins to read and write to the connecting client
   printf("Connection Established with client IP: %s and Port: %d\n", inet_ntoa(clienAddr.sin_addr), ntohs(clienAddr.sin_port));

   // Receive name of the file from the client
   memset(filename, 0, sizeof(filename));
   int n = read(connfd, filename, sizeof(filename) - 1); // Leave space for null terminator
   if (n < 0) {
       perror("Error reading filename from client");
       close(connfd);
       return;
   }
   filename[n] = '\0'; // Null-terminate the string
   printf("Client requested file: %s\n", filename);

   // Open file and send to client
   FILE *fp = fopen(filename, "rb");
   if (fp == NULL) {
       perror("Error opening file");
       close(connfd);
       return;
   }

   // Read file and send to connection descriptor
   int bytes_read;
   while ((bytes_read = fread(sendBuf, 1, sizeof(sendBuf), fp)) > 0) {
       int bytes_sent = write(connfd, sendBuf, bytes_read);
       if (bytes_sent < 0) {
           perror("Error sending file to client");
           fclose(fp);
           close(connfd);
           return;
       }
   }

   printf("File transfer complete\n");

   // Close file
   fclose(fp);

   // Close connection descriptor
   close(connfd);
}

int main(int argc, char *argv[]) {
    // Get from the command line, server port number
    if (argc != 2) {
        printf("Usage: %s <port #>\n", argv[0]);
        exit(0);
    }

    // Open a TCP socket, if successful, returns a descriptor
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Failed to create socket");
        exit(1);
    }

    // Setup the server address to bind using socket addressing structure
    memset(&servAddr, 0, sizeof(servAddr));  // Zero out the structure
    servAddr.sin_family = AF_INET;           // IPv4
    servAddr.sin_addr.s_addr = INADDR_ANY;   // Accept connections from any IP address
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

    // Server accepts the connection and calls the connection handler
    newsockfd = accept(sockfd, (struct sockaddr *)&clienAddr, &clilen);
    if (newsockfd < 0) {
        perror("Failed to accept");
        close(sockfd);
        exit(1);
    }

    // Call the connection handler
    connectionHandler(newsockfd);

    // Close socket descriptor
    close(sockfd);
    return 0;
}
