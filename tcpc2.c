/* 
* Name: Qi (Jerry) Wang
* Date: 8 October 2024
* Title: Lab3 - Step 2
* Description: This program implements a TCP server/client application using sockets.
*              The server accepts connections from clients and transfers a file
*              upon the client's request. It utilizes TCP/IP for reliable data transmission.
*              The client connects to the server and requests a file download, which
*              the server sends to the client, demonstrating basic file transfer using
*              socket programming.
*/

//COEN 146L : Lab3, step 2: TCP client requesting a file transfer from the server.
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <errno.h>
#include <arpa/inet.h>

#define BUF_SIZE 1024  // Define buffer size for file transfer

int main(int argc, char *argv[]){
    // Get from the command line, server IP, port number, src and dst files.
    if (argc != 5){
        printf ("Usage: %s <ip of server> <port #> <src_file> <dest_file>\n", argv[0]);
        exit(0);
    } 

    // Declare socket file descriptor and buffer
    int sockfd;
    char buf[BUF_SIZE];

    // Declare server address structure
    struct sockaddr_in servAddr;

    // Declare host
    struct hostent *host;

    // Get hostname
    host = (struct hostent *)gethostbyname(argv[1]);
    if (host == NULL) {
        fprintf(stderr, "Error: Invalid host\n");
        exit(1);
    }

    // Open a socket, if successful, returns socket descriptor
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Error: Could not create socket");
        exit(1);
    }

    // Set the server address using socket addressing structure
    memset(&servAddr, 0, sizeof(servAddr));  // Zero out the structure
    servAddr.sin_family = AF_INET;           // IPv4
    servAddr.sin_port = htons(atoi(argv[2])); // Port number from command line

    // Copy the server's address to the server address structure
    memcpy(&servAddr.sin_addr.s_addr, host->h_addr, host->h_length);

    // Connect to the server
    if (connect(sockfd, (struct sockaddr *)&servAddr, sizeof(servAddr)) < 0) {
        perror("Error: Could not connect to server");
        close(sockfd);
        exit(1);
    }
    printf("Connected to server at %s:%s\n", argv[1], argv[2]);

    // Client sends the name of the file to retrieve from the server
    if (write(sockfd, argv[3], strlen(argv[3]) + 1) < 0) {
        perror("Error: Could not send filename to server");
        close(sockfd);
        exit(1);
    }
    printf("Requested file: %s\n", argv[3]);

    // Client begins to read from the server and write to the destination file
    FILE *fp = fopen(argv[4], "wb");
    if (fp == NULL) {
        perror("Error: Could not open file to write");
        close(sockfd);
        exit(1);
    }

    int bytesReceived;
    while ((bytesReceived = read(sockfd, buf, BUF_SIZE)) > 0) {
        if (fwrite(buf, sizeof(char), bytesReceived, fp) != bytesReceived) {
            perror("Error: Could not write to file");
            fclose(fp);
            close(sockfd);
            exit(1);
        }
    }

    if (bytesReceived < 0) {
        perror("Error: Failed to receive file from server");
    } else {
        printf("File received successfully\n");
    }

    // Close file and socket descriptor
    fclose(fp);
    close(sockfd);

    return 0;
}
