//BROADCAST SERVER
// Server Program For Broadcasting
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
    struct sockaddr_in serv_addr;
int listenfd, w, BP;
unsigned short serv_port = 25050;
char serv_ip[] = "127.0.0.1"; // Broadcast address (change if needed)
char rbuff[128] = "Hello, this is a broadcast meassage!,Simran";
int main()
{
    BP = 1; // Enable Broadcast Flag
    // Create UDP Socket
    listenfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (listenfd < 0)
    {
        perror("Socket creation Failed");
        exit(1);
    }
    // Enable Broadcast permission
    if (setsockopt(listenfd, SOL_SOCKET, SO_BROADCAST, (void *)&BP, sizeof(BP)) < 0)
    {
        perror("Error Enabling Broadcast option");
        close(listenfd);
        exit(1);
    }
    // Intialise server address structure
    bzero(&serv_addr, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(serv_port);
    serv_addr.sin_addr.s_addr = inet_addr(serv_ip);
    // Use specific Broadcast IP
    printf("UDP BROADCAST SERVER STARTED on %s:%d\n", serv_ip, serv_port);
    while (1)
    {
        w = sendto(listenfd, rbuff, strlen(rbuff) + 1, 0, (struct sockaddr *)&serv_addr, sizeof(serv_addr));
        if (w < 0)
            perror("Cannot send Broadcast Message");
        else
            printf("Broadcast: %s\n", rbuff);
        sleep(3); // wait 3 seconds before next broadcast
    }
    //(Unreachable,but good practice)
    close(listenfd);
    return 0;
}