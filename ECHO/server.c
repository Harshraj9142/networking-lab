// ECHO SERVER:
// Server Program
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
struct sockaddr_in serv_addr, cli_addr;
int listenfd, connfd, r, w, val, cli_addr_len;
unsigned short serv_port = 25050;
char serv_ip[] = "127.0.0.1";
char buff[128];
int main()
{
    // initializing server socket address structure with zero
    bzero(&serv_addr, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET; // address family
    serv_addr.sin_port = htons(serv_port);
    inet_aton(serv_ip, (&serv_addr.sin_addr));
    printf("\n TCP ECHO SERVER.\n");
    // creating socket
    if ((listenfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        printf("\n SERVER ERROR: Cannot create the socket\n");
        exit(1);
    }
    // binding server socket address structure
    if ((bind(listenfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr))) < 0)
    {
        printf("\n SERVER ERROR: Server cannot bind!");
        close(listenfd);
        exit(1);
    }
    // listen to client connection requests
    if ((listen(listenfd, 5)) < 0)
    {
        printf("\n SERVER ERROR:Server cannot listen\n");
        close(listenfd);
        exit(1);
    }
    cli_addr_len = sizeof(cli_addr);
    for (;;)
    {
        printf("\nSERVER: Listening for Clients..... press ctrl+c to stop echo server\n");
        // accept client connection
        if ((connfd = accept(listenfd, (struct sockaddr *)&cli_addr, &cli_addr_len)) < 0)
        {
            printf("\n SERVER ERROR: Cannot accept client connections.\n");
            close(listenfd);
            exit(1);
        }
        printf("\n SERVER: Connection from client %s accepted.\n", inet_ntoa(cli_addr.sin_addr));
        if ((r = read(connfd, buff, 128)) < 0)
            printf("\nSERVER ERROR: Cannor receive message from the client.\n");
        else
        {
            buff[r] = '\0';
            // echo back the message received from the client
            if ((w = write(connfd, buff, 128)) < 0)
                printf("\nSERVER ERROR: Server cannot send message to the client.\n");
            else
                printf("\nServer: Echoed back %s to %s.\n", buff, inet_ntoa(cli_addr.sin_addr));
        }
    }
}