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

#define DEFAULT_PORT 5050
#define BUF_SIZE 256
#define QLEN 6



int main(int argc, char *argv[])
{
    int port = (argc > 1) ? atoi(argv[1]) : DEFAULT_PORT;
    
    WSADATA data;
    int iResult = WSAStartup(MAKEWORD(2, 2), &data);
    
    if (iResult != 0)
    {
        printf("[SERVER] WSAStartup fallita: %d\n", iResult);
        return -1;
    }
    
    int descrittoreSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    
    if (descrittoreSocket < 0)
    {
        printf("[SERVER] socket fallita: %d\n", WSAGetLastError());
        WSACleanup();
        return -1;
    }
    
    struct sockaddr_in server;
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = inet_addr("127.0.0.1");
    server.sin_port = htons(port);
    
    if (bind(descrittoreSocket, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        printf("[SERVER] bind fallita: %d\n", WSAGetLastError());
        closesocket(descrittoreSocket);
        WSACleanup();
        return -1;
    }
    
    if (listen(descrittoreSocket, QLEN) < 0)
    {
        printf("[SERVER] listen fallita: %d\n", WSAGetLastError());
        closesocket(descrittoreSocket);
        WSACleanup();
        return -1;
    }
    
    printf("[SERVER] In ascolto sulla porta %d...\n", port);
    
    struct sockaddr_in client;
    int clientLen;
    int clientSocket;
    int stringLen;
    
    for (;;)
    {
        clientLen = sizeof(client);
        
        if ((clientSocket = accept(descrittoreSocket, (struct sockaddr *)&client, &clientLen)) < 0)
        {
            printf("[SERVER] accept fallita: %d\n", WSAGetLastError());
            continue;
        }
        
        printf("[SERVER] Connessione riuscita. Indirizzo client: %s\n", inet_ntoa(client.sin_addr));
        char* conn = "[SERVER] connessione avvenuta\n";
        stringLen = strlen(conn);
        
        if (send(clientSocket, conn, stringLen, 0) != stringLen)
        {
            printf("[SERVER] Invio fallito; termino il programma");
            closesocket(clientSocket);
            WSACleanup();
            continue;
        }
        
        char buf[BUF_SIZE];
        int res = 0;
        char reply[BUF_SIZE];
        
        while (res != 100)
        {
            int total = 0, n;
            int n1, n2, n3;
            
            while (total < BUF_SIZE - 1 && (n = recv(clientSocket, buf + total, BUF_SIZE - 1 - total, 0)) > 0)
            {
                total += n;
                if (memchr(buf, '\n', total))
                {
                    break;
                }
            }
            
            if (n <= 0 && total == 0)
            {
                printf("[SERVER] Client disconnesso\n");
                break;
            }
            
            buf[total] = '\0';
            
            if (sscanf(buf, "%d %d %d", &n1, &n2, &n3) == 3)
            {
                int res = n1 + n2 - n3;
                
                if (res == 100)
                {
                    printf("[SERVER] La somma di %d + %d - %d = %d\n", n1, n2, n3, res);
                    snprintf(reply, sizeof(reply), "%s", "QUIT");
                }
                else
                {
                    printf("[SERVER] La somma di %d + %d - %d = %d\n", n1, n2, n3, res);
                    snprintf(reply, sizeof(reply), "%d\n", res);
                }
            }
            else
            {
                printf("[SERVER] Richiesta non valida: %s", buf);
                snprintf(reply, sizeof(reply), "[SERVER] ERRORE: servono tre numeri interi\n");
            }
                
            if (send(clientSocket, reply, (int)strlen(reply), 0) < 0)
            {
                printf("[SERVER] send fallita: %d\n", WSAGetLastError());
                closesocket(descrittoreSocket);
                WSACleanup();
                break;
            }
        }
        
        closesocket(clientSocket);
    }
    
    closesocket(descrittoreSocket);
    WSACleanup();
    return 0;
}
