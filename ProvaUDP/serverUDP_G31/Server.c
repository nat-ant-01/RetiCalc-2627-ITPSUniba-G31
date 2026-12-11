#if defined WIN32
#include <winsock.h>
#else
#define closesocket close
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUF_SIZE 256
#define PORT 48000



void ErrorHandler(const char *errorMessage)
{
	printf("%s\n", errorMessage);
}

void ClearWinSock()
{
	#if defined WIN32
	WSACleanup();
	#endif
}



int main(void)
{
	#if defined WIN32
	WSADATA wsaData;
	int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);

	if (iResult != 0)
	{
		printf("[SERVER] WSAStartup() fallita \n");
		return -1;
	}
	#endif

	int descrittoreSocket;

	if ((descrittoreSocket = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0)
	{
		ErrorHandler("[SERVER] socket() fallita \n");
		ClearWinSock();
		return -1;
	}

	struct sockaddr_in server;
	memset(&server, 0, sizeof(server));
	server.sin_family = AF_INET;
	server.sin_port = htons(PORT);
	server.sin_addr.s_addr = inet_addr("127.0.0.1");

	if (bind(descrittoreSocket, (struct sockaddr *)&server, sizeof(server)) < 0)
	{
		ErrorHandler("[SERVER] bind() fallita \n");
		closesocket(descrittoreSocket);
		ClearWinSock();
		return -1;
	}

	printf("[SERVER] In attesa di pacchetti sulla porta %d...\n", PORT);

	struct sockaddr_in client;
	int clientLen;
	char buf[BUF_SIZE];
	int recvMsgSize;
	int first = 1;

	for (;;)
	{
		clientLen = sizeof(client);
		recvMsgSize = recvfrom(descrittoreSocket, buf, BUF_SIZE - 1, 0, (struct sockaddr *)&client, &clientLen);

		if (recvMsgSize < 0)
		{
			ErrorHandler("[SERVER] recvfrom() fallita \n");
			continue;
		}

		buf[recvMsgSize] = '\0';

		if (recvMsgSize == 0)
		{
			printf("[SERVER] Il client %s ha terminato la sessione. \n", inet_ntoa(client.sin_addr));
			first = 1;

			continue;
		}

		if (first)
		{
			struct hostent *host = gethostbyaddr((char *)&client.sin_addr, sizeof(client.sin_addr), AF_INET);
			const char *clientName = (host != NULL) ? host->h_name : inet_ntoa(client.sin_addr);

			printf("[SERVER] Messaggio ricevuto dal client con nomehost: %s (messaggio: \"%s\") \n", clientName, buf);

			if (sendto(descrittoreSocket, "OK", (int)strlen("OK"), 0, (struct sockaddr *)&client, sizeof(client)) != (int)strlen("OK"))
			{
				ErrorHandler("[SERVER] sendto() fallita \n");
			}

			first = 0;

			continue;
		}

		printf("[SERVER] Ricevuto: %s \n", buf);

		for (int i = 0; buf[i] != '\0'; i++)
		{
			switch (buf[i])
			{
				case 'a': case 'e': case 'i': case 'o': case 'u':
					buf[i] = (char)(buf[i] - 'a' + 'A');
					break;
				default:
					break;
			}
		}

		if (sendto(descrittoreSocket, buf, recvMsgSize, 0, (struct sockaddr *)&client, sizeof(client)) != recvMsgSize)
		{
			ErrorHandler("[SERVER] sendto() fallita \n");
		}
	}

	closesocket(descrittoreSocket);
	ClearWinSock();
	return 0;
}
