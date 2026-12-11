#if defined WIN32
#include <winsock.h>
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

static int readMessage(char *buf, int size)
{
	if (fgets(buf, size, stdin) == NULL)
	{
		buf[0] = '\0';
		return 0;
	}

	buf[strcspn(buf, "\r\n")] = '\0';

	return 1;
}

static int getAnswer(int sock, struct sockaddr_in *servAddr, char *buf)
{
	struct sockaddr_in fromAddr;
	int fromSize = sizeof(fromAddr);
	int len;

	if ((len = recvfrom(sock, buf, BUF_SIZE - 1, 0, (struct sockaddr *)&fromAddr, &fromSize)) < 0)
	{
		ErrorHandler("[CLIENT] recvfrom() fallita \n");
		return -1;
	}

	if (servAddr->sin_addr.s_addr != fromAddr.sin_addr.s_addr || servAddr->sin_port != fromAddr.sin_port)
	{
		printf("[CLIENT] Errore: ricevuto un pacchetto da un host sconosciuto. \n");
		return -1;
	}

	buf[len] = '\0';

	return len;
}



int main(void)
{
	#if defined WIN32
	WSADATA wsaData;
	int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);

	if (iResult != 0)
	{
		printf("[CLIENT] WSAStartup() fallita \n");
		return -1;
	}
	#endif

	int descrittoreSocket;
	char echoString[BUF_SIZE];
	char echoBuffer[BUF_SIZE];
	int echoStringLen;
	int resStringLen;

	if ((descrittoreSocket = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0)
	{
		ErrorHandler("[CLIENT] socket() fallita \n");
		ClearWinSock();
		return -1;
	}

	struct sockaddr_in server;
	memset(&server, 0, sizeof(server));
	server.sin_family = AF_INET;
	server.sin_port = htons(PORT);
	server.sin_addr.s_addr = inet_addr("127.0.0.1");

	printf("[CLIENT] Messaggio iniziale da inviare al server: ");
	fflush(stdout);
	readMessage(echoString, sizeof(echoString));

	if (strlen(echoString) == 0)
	{
		strcpy(echoString, "Ciao");
	}

	echoStringLen = (int)strlen(echoString);

	if (sendto(descrittoreSocket, echoString, echoStringLen, 0, (struct sockaddr *)&server, sizeof(server)) != echoStringLen)
	{
		ErrorHandler("[CLIENT] sendto() fallita \n");
		closesocket(descrittoreSocket);
		ClearWinSock();
		return -1;
	}

	if (getAnswer(descrittoreSocket, &server, echoBuffer) < 0)
	{
		closesocket(descrittoreSocket);
		ClearWinSock();
		return -1;
	}

	printf("[CLIENT] Ricevuto: %s\n", echoBuffer);

	for (;;)
	{
		printf("[CLIENT] Messaggio da inviare al server: ");
		fflush(stdout);

		int ok = readMessage(echoString, sizeof(echoString));
		echoStringLen = (int)strlen(echoString);

		if (!ok || echoStringLen == 0)
		{
			if (sendto(descrittoreSocket, "", 0, 0, (struct sockaddr *)&server, sizeof(server)) != 0)
			{
				ErrorHandler("[CLIENT] sendto() fallita \n");
			}

			break;
		}

		if (sendto(descrittoreSocket, echoString, echoStringLen, 0, (struct sockaddr *)&server, sizeof(server)) != echoStringLen)
		{
			ErrorHandler("[CLIENT] sendto() fallita \n");
			break;
		}

		resStringLen = getAnswer(descrittoreSocket, &server, echoBuffer);

		if (resStringLen < 0)
		{
			break;
		}

		printf("[CLIENT] Vocali maiuscole ricevute: ");

		for (int i = 0; i < resStringLen; i++)
		{
			switch (echoBuffer[i])
			{
				case 'A': case 'E': case 'I': case 'O': case 'U':
					printf("%c ", echoBuffer[i]);
					break;
				default:
					break;
			}
		}

		printf("\n");
	}

	closesocket(descrittoreSocket);
	ClearWinSock();
	return 0;
}
