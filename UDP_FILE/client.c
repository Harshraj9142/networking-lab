// UDP FILE CLIENT
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
unsigned short serv_port = 25050; /* server port */
char serv_ip[] = "127.0.0.1";     /* server IP - change as needed */
char buffer[1024];                /* buffer for file chunks */
int main()
{
    FILE *fp;
    int sockfd, r, w;
    struct sockaddr_in serv_addr;
    socklen_t serv_len = sizeof(serv_addr);
    char prefix[16], filename[256], newfilename[300];
    char file_list[4096]; // bigger to accommodate lists
    ssize_t n;
    printf("Enter the first letter or prefix of the files you want to search for: ");
    if (scanf("%15s", prefix) != 1)
    {
        fprintf(stderr, "Invalid input\n");
        return 1;
    }
    bzero(&serv_addr, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(serv_port);
    if (inet_aton(serv_ip, &serv_addr.sin_addr) == 0)
    {
        fprintf(stderr, "Invalid server IP address\n");
        return 1;
    }
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        perror("CLIENT ERROR: Cannot create socket");
        exit(1);
    }
    // Step 2: Send the prefix to the server
    n = sendto(sockfd, prefix, strlen(prefix), 0, (struct sockaddr *)&serv_addr, serv_len);
    if (n < 0)
    {
        perror("CLIENT ERROR: sendto prefix failed");
        close(sockfd);
        exit(1);
    }
    // Step 3: Receive the list of files from the server
    bzero(file_list, sizeof(file_list));
    n = recvfrom(sockfd, file_list, sizeof(file_list) - 1, 0, (struct sockaddr *)&serv_addr, &serv_len);
    if (n < 0)
    {
        if (errno == EWOULDBLOCK || errno == EAGAIN)
            fprintf(stderr, "CLIENT ERROR: timeout waiting for server response\n");
        else
            perror("CLIENT ERROR: recvfrom failed");
        close(sockfd);
        exit(1);
    }
    file_list[n] = '\0';
    printf("Files available starting with '%s':\n%s", prefix, file_list);
    printf("Enter the filename you want to download: ");
    if (scanf("%255s", filename) != 1)
    {
        fprintf(stderr, "Invalid input\n");
        close(sockfd);
        return 1;
    }
    // Step 6: Send the selected filename to the server
    n = sendto(sockfd, filename, strlen(filename), 0, (struct sockaddr *)&serv_addr, serv_len);
    if (n < 0)
    {
        perror("CLIENT ERROR: sendto filename failed");
        close(sockfd);
        exit(1);
    }
    // Step 7: Open a new file to save the received data
    snprintf(newfilename, sizeof(newfilename), "received_%s", filename);
    fp = fopen(newfilename, "wb");
    if (fp == NULL)
    {
        perror("CLIENT ERROR: Cannot open file to write");
        close(sockfd);
        exit(1);
    }
    // Step 8: Receive the file data from the server
    printf("CLIENT: Receiving file...\n");
    for (;;)
    {
        bzero(buffer, sizeof(buffer));
        n = recvfrom(sockfd, buffer, sizeof(buffer), 0, (struct sockaddr *)&serv_addr, &serv_len);
        if (n < 0)
        {
            if (errno == EWOULDBLOCK || errno == EAGAIN)
            {
                fprintf(stderr, "CLIENT ERROR: timeout waiting for file data\n");
            }
            else
            {
                perror("CLIENT ERROR: recvfrom failed");
            }
            fclose(fp);
            remove(newfilename);
            close(sockfd);
            return 1;
        }
        // Check for server error
        if (n >= 6 && strncmp(buffer, "ERROR:", 6) == 0)
        {
            fprintf(stderr, "SERVER ERROR: %.*s\n", (int)n, buffer);
            fclose(fp);
            remove(newfilename);
            close(sockfd);
            return 0;
        }
        // Check for EOF marker
        if (n == 8 && strncmp(buffer, "FILE_END", 8) == 0)
        {
            printf("CLIENT: Received EOF marker. File download complete.\n");
            break;
        }
        // Write chunk to file
        w = fwrite(buffer, 1, n, fp);
        if (w < n)
        {
            perror("CLIENT ERROR: Write to file failed");
            fclose(fp);
            close(sockfd);
            return 1;
        }
    }
    printf("File received and saved as %s\n", newfilename);
    fclose(fp);
    close(sockfd);
    return 0;
}