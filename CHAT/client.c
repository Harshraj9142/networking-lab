//CHAT CLIENT
// TCP ITERATIVE CHAT CLIENT PROGRAM
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
    struct sockaddr_in serv_addr;
int skfd, r, w;
unsigned short serv_port = 25050; /*server port number*/
char serv_ip[] = "127.0.0.1";     /*server IP address*/
char buff[128];                   /*buffer for receiving messages*/
char client_msg[128];             /*buffer for client messages*/
int main()
{
    /*Initialize server address structure*/
    bzero(&serv_addr, sizeof(serv_addr));
    /*Fill server address structure*/
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(serv_port);
    inet_aton(serv_ip, &serv_addr.sin_addr);
    printf("\nTCP ITERATIVE CHAT CLIENT.\n");
    /*Create socket*/
    if ((skfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        printf("\nCLIENT ERROR: Cannot create socket.\n");
        exit(1);
    }
    /*Connect to server*/
    if ((connect(skfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr))) < 0)
    {
        printf("\nCLIENT ERROR: Cannot connect to server.\n");
        close(skfd);
        exit(1);
    }
    printf("\nCLIENT: Connected to server %s:%d\n", serv_ip, serv_port);
    printf("CLIENT: Chat session started. Type 'STOP' to end session.\n");
    /*Chat loop*/
    while (1)
    {
        /*Clear buffers*/
        bzero(client_msg, sizeof(client_msg));
        bzero(buff, sizeof(buff));
        /*Get client message*/
        printf("\nClient: ");
        fgets(client_msg, sizeof(client_msg), stdin);
        /*Remove newline character*/
        client_msg[strcspn(client_msg, "\n")] = '\0';
        /*Send message to server*/
        if ((w = write(skfd, client_msg, strlen(client_msg))) < 0)
        {
            printf("\nCLIENT ERROR: Cannot send message to server\n");
            break;
        }
        /*Check if client wants to stop*/
        if (strcmp(client_msg, "stop") == 0)
        {
            printf("\nCLIENT: Chat session ended by client.\n");
            break;
        }
        /*Receive server's response*/
        if ((r = read(skfd, buff, sizeof(buff) - 1)) <= 0)
        {
            printf("\nCLIENT: Server disconnected or error in receiving message\n");
            break;
        }
        buff[r] = '\0';
        /*Check if server wants to stop*/
        if (strcmp(buff, "stop") == 0)
        {
            printf("\nCLIENT: Chat session ended by server.\n");
            break;
        }
        printf("Server: %s", buff);
    }
    /*Close socket*/
    close(skfd);
    printf("\nCLIENT: Connection closed.\n");
    return 0;
}