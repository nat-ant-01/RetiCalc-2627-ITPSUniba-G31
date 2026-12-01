#if defined WIN32
#include <winsock2.h>
#else
#define closesocket close
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUF_SIZE 256

void ClearWinSock() 
{
#if defined WIN32
    WSACleanup();
#endif
}

int main(void) 
{
    #if defined WIN32
    WSADATA data;
    int iResult = WSAStartup(MAKEWORD(2, 2), &data);

    if (iResult != 0) 
    {
        printf("[CLIENT] WSAStartup() fallita: %d\n", iResult);
        return -1;
    }
    #endif

    int descrittoreSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (descrittoreSocket < 0) 
    {
        printf("[CLIENT] Creazione socket fallita");
        ClearWinSock();
        return -1;
    }

    char address[15] = "\0";
    int port;

    printf("[CLIENT] Server a cui connettersi: ");
    scanf("%s", address);
    printf("[CLIENT] Numero di porta del Server: ");
    scanf("%d", &port);

    struct sockaddr_in server;
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = inet_addr(address);
    server.sin_port = htons(port);

    if (connect(descrittoreSocket, (struct sockaddr*) &server, sizeof(server)) < 0) 
    {
        printf("[CLIENT] connect() fallita");
        closesocket(descrittoreSocket);
        ClearWinSock();
        return -1;
    }

    int dataRecv;
    char buf[BUF_SIZE];

    if ((dataRecv = recv(descrittoreSocket, buf, BUF_SIZE - 1, 0)) <= 0) 
    {
        printf("[CLIENT] Messaggio non arrivato; termino il programma");
        closesocket(descrittoreSocket);
        return -1;
    }

    printf("%s\n", buf);

    for (;;) 
    {
        int n1;
        int n2;
        int n3;

        printf("[CLIENT] Inserire il primo numero: ");
        scanf("%d", &n1);
        printf("[CLIENT] Inserire il secondo numero: ");
        scanf("%d", &n2);
        printf("[CLIENT] Inserire il terzo numero: ");
        scanf("%d", &n3);

        char msg[BUF_SIZE];
        snprintf(msg, sizeof(msg), "%d %d %d\n", n1, n2, n3);
        printf("[CLIENT] Invio: %d %d %d\n", n1, n2, n3);

        if (send(descrittoreSocket, msg, (int) strlen(msg), 0) < 0) 
        {
            printf("[CLIENT] send() fallita");
            closesocket(descrittoreSocket);
            ClearWinSock();
            return -1;
        }

        char res[BUF_SIZE];
        int n;

        if ((n = recv(descrittoreSocket, res, BUF_SIZE - 1, 0)) <= 0) 
        {
            printf("[CLIENT] recv() fallita");
            closesocket(descrittoreSocket);
            ClearWinSock();
            return -1;
        }

        res[n] = '\0';
        printf("[CLIENT] Risposta del server: %s", res);

        if (strcmp(res, "QUIT") == 0) 
        {
            break;
        }
    }

    closesocket(descrittoreSocket);
    ClearWinSock();
    return 0;
}
