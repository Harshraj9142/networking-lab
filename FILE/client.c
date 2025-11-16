// FILE CLIENT
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
struct sockaddr_in serv_addr;
int sockfd, r, w;
unsigned short serv_port = 25050; /* server port */
char serv_ip[] = "127.0.0.1";     /* server IP */
char buffer[1024];                /* buffer for file chunks */
int main()
{
    FILE *fp;
    char prefix[2], filename[256], newfilename[300];
    char file_list[1024]; // To store the list of files from the server
    int file_choice;
    // Step 1: Ask the user for the prefix to search for
    printf("Enter the first letter or prefix of the files you want to search for: ");
    scanf("%1s", prefix); // Reading only one character
    bzero(&serv_addr, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(serv_port);
    inet_aton(serv_ip, &serv_addr.sin_addr);
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        perror("CLIENT ERROR: Cannot create socket");
        exit(1);
    }
    if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0)
    {
        perror("CLIENT ERROR: Cannot connect to server");
        close(sockfd);
        exit(1);
    }
    // Step 2: Send the prefix to the server
    w = write(sockfd, prefix, strlen(prefix));
    if (w < 0)
    {
        perror("CLIENT ERROR: Write to socket failed");
        close(sockfd);
        exit(1);
    }
    // Step 3: Receive the list of files from the server
    bzero(file_list, sizeof(file_list));
    r = read(sockfd, file_list, sizeof(file_list) - 1); // Read the file list from server
    if (r < 0)
    {
        perror("CLIENT ERROR: Read from socket failed");
        close(sockfd);
        exit(1);
    }
    file_list[r] = '\0'; // Null-terminate the received list
    // Step 4: Display the list of files to the user
    printf("Files available starting with '%s':\n%s", prefix, file_list);
    // Step 5: Ask the user to select a file from the list
    printf("Enter the filename you want to download: ");
    scanf("%255s", filename);
    // Step 6: Send the selected filename to the server
    w = write(sockfd, filename, strlen(filename));
    if (w < 0)
    {
        perror("CLIENT ERROR: Write to socket failed");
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
    while ((r = read(sockfd, buffer, sizeof(buffer))) > 0)
    {
        // Check if the server sent an error message
        if (r >= 6 && strncmp(buffer, "ERROR:", 6) == 0)
        {
            printf("SERVER ERROR: %.*s", r, buffer);
            fclose(fp);
            remove(newfilename);
            close(sockfd);
            return 0;
        }
        w = fwrite(buffer, 1, r, fp);
        if (w < r)
        {
            perror("CLIENT ERROR: Write to file failed");
            break;
        }
    }
    if (r < 0)
        perror("CLIENT ERROR: Read from socket failed");
    printf("File received and saved as %s\n", newfilename);
    fclose(fp);
    close(sockfd);
    return 0;
}