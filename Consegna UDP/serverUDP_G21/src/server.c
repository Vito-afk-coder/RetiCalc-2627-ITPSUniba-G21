#if defined WIN32 || defined _WIN32
#include <winsock2.h>
typedef int socklen_type;
#else
#define closesocket close
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netdb.h>
#include <unistd.h>
typedef socklen_t socklen_type;
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define DEFAULT_PORT 56700
#define BUFFERSIZE 512

void ErrorHandler(char *errorMessage) {
    printf("%s", errorMessage);
}

void ClearWinSock() {
#if defined WIN32 || defined _WIN32
    WSACleanup();
#endif
}

/* converte in maiuscolo ogni vocale della stringa */
void vocaliMaiuscole(char *s) {
    for (; *s != '\0'; s++) {
        switch (*s) {
            case 'a': case 'e': case 'i': case 'o': case 'u':
                *s = (char)toupper((unsigned char)*s);
                break;
            default:
                break;
        }
    }
}

int main(int argc, char *argv[]) {
    int port = DEFAULT_PORT;
    if (argc > 1) {
        port = atoi(argv[1]);
    }
    if (port <= 0 || port > 65535) {
        printf("bad port number\n");
        return -1;
    }

#if defined WIN32 || defined _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        ErrorHandler("Error at WSAStartup()\n");
        return -1;
    }
#endif

    int sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock < 0) {
        ErrorHandler("socket() failed\n");
        ClearWinSock();
        return -1;
    }

    struct sockaddr_in sad;
    memset(&sad, 0, sizeof(sad));
    sad.sin_family = AF_INET;
    sad.sin_addr.s_addr = htonl(INADDR_ANY);
    sad.sin_port = htons((unsigned short)port);

    if (bind(sock, (struct sockaddr *)&sad, sizeof(sad)) < 0) {
        ErrorHandler("bind() failed\n");
        closesocket(sock);
        ClearWinSock();
        return -1;
    }

    printf("Server UDP in attesa sulla porta %d...\n", port);

    struct sockaddr_in cad;
    socklen_type cadLen;
    char buf[BUFFERSIZE];
    int primo;

    while (1) {
        cadLen = sizeof(cad);
        int n = recvfrom(sock, buf, BUFFERSIZE - 1, 0, (struct sockaddr *)&cad, &cadLen);
        if (n < 0) {
            ErrorHandler("recvfrom() failed\n");
            continue;
        }
        buf[n] = '\0';

        /* risoluzione inversa DNS: nome host del client */
        struct hostent *h = gethostbyaddr((char *)&cad.sin_addr, sizeof(cad.sin_addr), AF_INET);
        const char *nomehost = (h != NULL) ? h->h_name : inet_ntoa(cad.sin_addr);

        /* il messaggio di contatto "[MSG]" riceve "OK" (contiene caratteri non alfanumerici, quindi non puo' coincidere con l'input utente); i successivi sono stringhe da elaborare */
        primo = (strcmp(buf, "[MSG]") == 0);

        if (primo) {
            printf("%s ricevuto dal client con nomehost: %s\n", buf, nomehost);
            strcpy(buf, "OK");
        } else {
            printf("Stringa ricevuta dal client %s: %s\n", nomehost, buf);
            vocaliMaiuscole(buf);
        }

        fflush(stdout);
        if (sendto(sock, buf, (int)strlen(buf), 0, (struct sockaddr *)&cad, sizeof(cad)) != (int)strlen(buf)) {
            ErrorHandler("sendto() failed\n");
        }
    }

    closesocket(sock);
    ClearWinSock();
    return 0;
}