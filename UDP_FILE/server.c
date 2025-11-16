//UDP FILE SERVER
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <dirent.h>
#include <errno.h>
    unsigned short serv_port = 25050; /* port number */
char serv_ip[] = "127.0.0.1";         /* listen on all interfaces */
char buffer[1024];                    /* buffer for file chunks */
int main()
{
    FILE *fp;
    int sockfd, r, w;
    struct sockaddr_in serv_addr, cli_addr;
    socklen_t cli_len = sizeof(cli_addr);
    char filename[256], prefix[256];
    struct dirent *entry;
    DIR *dp;
    char file_list[4096]; // bigger to allow longer lists
    char msg[512];
    bzero(&serv_addr, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(serv_port);
    serv_addr.sin_addr.s_addr = INADDR_ANY; // listen on all interfaces
    printf("\nUDP ITERATIVE FILE TRANSFER SERVER.\n");
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        perror("SERVER ERROR: Cannot create socket");
        exit(1);
    }
    if (bind(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0)
    {
        perror("SERVER ERROR: Cannot bind");
        close(sockfd);
        exit(1);
    }
    for (;;)
    {
        printf("\nSERVER: Waiting for client request...\n");
        // Receive prefix from client
        bzero(prefix, sizeof(prefix));
        cli_len = sizeof(cli_addr);
        r = recvfrom(sockfd, prefix, sizeof(prefix) - 1, 0, (struct sockaddr *)&cli_addr, &cli_len);
        if (r < 0)
        {
            perror("SERVER ERROR: recvfrom prefix failed");
            continue;
        }
        prefix[r] = '\0';
        printf("SERVER: Request from %s:%d for files starting with '%s'\n",
               inet_ntoa(cli_addr.sin_addr), ntohs(cli_addr.sin_port), prefix);
        // List files starting with the provided prefix
        dp = opendir("./");
        if (dp == NULL)
        {
            perror("SERVER ERROR: Cannot open directory");
            snprintf(msg, sizeof(msg), "ERROR: Cannot open directory\n");
            sendto(sockfd, msg, strlen(msg), 0, (struct sockaddr *)&cli_addr, cli_len);
            continue;
        }
        bzero(file_list, sizeof(file_list));
        while ((entry = readdir(dp)) != NULL)
        {
            if (strncmp(entry->d_name, prefix, strlen(prefix)) == 0)
            {
                // skip directories "." and ".."
                if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
                    continue;
                strncat(file_list, entry->d_name, sizeof(file_list) - strlen(file_list) - 1);
                strncat(file_list, "\n", sizeof(file_list) - strlen(file_list) - 1);
            }
        }
        closedir(dp);
        if (strlen(file_list) == 0)
        {
            snprintf(msg, sizeof(msg), "No files found with the specified prefix.\n");
            sendto(sockfd, msg, strlen(msg), 0, (struct sockaddr *)&cli_addr, cli_len);
            printf("SERVER: No files found with prefix '%s'\n", prefix);
            continue;
        }
        // Send list of files to client
        printf("SERVER: Sending list of files to client:\n%s\n", file_list);
        sendto(sockfd, file_list, strlen(file_list), 0, (struct sockaddr *)&cli_addr, cli_len);
        // Receive the filename chosen by the client
        bzero(filename, sizeof(filename));
        cli_len = sizeof(cli_addr);
        r = recvfrom(sockfd, filename, sizeof(filename) - 1, 0, (struct sockaddr *)&cli_addr, &cli_len);
        if (r <= 0)
        {
            perror("SERVER ERROR: Cannot read filename");
            continue;
        }
        filename[r] = '\0';
        printf("SERVER: Client requested file: %s\n", filename);
        // Open requested file
        fp = fopen(filename, "rb");
        if (fp == NULL)
        {
            snprintf(msg, sizeof(msg), "ERROR: File not found\n");
            sendto(sockfd, msg, strlen(msg), 0, (struct sockaddr *)&cli_addr, cli_len);
            printf("SERVER: File not found: %s\n", filename);
            continue;
        }
        printf("SERVER: Sending file...\n");
        // Send file data in chunks
        while ((r = fread(buffer, 1, sizeof(buffer), fp)) > 0)
        {
            ssize_t sent = sendto(sockfd, buffer, r, 0, (struct sockaddr *)&cli_addr, cli_len);
            if (sent < 0)
            {
                perror("SERVER ERROR: sendto failed");
                break;
            }
            // Optional: small usleep to avoid overwhelming network (comment/uncomment as needed)
            // usleep(1000);
        }
        fclose(fp);
        // Send EOF marker
        sendto(sockfd, "FILE_END", 8, 0, (struct sockaddr *)&cli_addr, cli_len);
        printf("SERVER: File sent and EOF marker sent to client %s:%d\n",
               inet_ntoa(cli_addr.sin_addr), ntohs(cli_addr.sin_port));
    }
    close(sockfd);
    return 0;
}