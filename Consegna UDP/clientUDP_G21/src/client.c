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

#define BUFFERSIZE 512

void ErrorHandler(char *errorMessage) {
    printf("%s", errorMessage);
}

void ClearWinSock() {
#if defined WIN32 || defined _WIN32
    WSACleanup();
#endif
}

/* legge una riga da stdin e toglie il newline finale; ritorna 0 se EOF */
int leggiRiga(char *dest, int size) {
    if (fgets(dest, size, stdin) == NULL) {
        return 0;
    }
    dest[strcspn(dest, "\r\n")] = '\0';
    return 1;
}

/* ritorna 1 se la stringa contiene solo lettere e cifre */
int alfanumerica(const char *s) {
    for (; *s != '\0'; s++) {
        if (!isalnum((unsigned char)*s)) {
            return 0;
        }
    }
    return 1;
}

int main(void) {
    char nomeHost[128];
    char portStr[32];

#if defined WIN32 || defined _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        ErrorHandler("Error at WSAStartup()\n");
        return -1;
    }
#endif

    printf("Inserisci il nome dell'host del server (es. localhost): ");
    if (!leggiRiga(nomeHost, sizeof(nomeHost)) || strlen(nomeHost) == 0) {
        ErrorHandler("Nome host non valido\n");
        ClearWinSock();
        return -1;
    }

    printf("Inserisci il numero di porta del Server: ");
    if (!leggiRiga(portStr, sizeof(portStr))) {
        ErrorHandler("Numero di porta non valido\n");
        ClearWinSock();
        return -1;
    }
    int port = atoi(portStr);
    if (port <= 0 || port > 65535) {
        ErrorHandler("Numero di porta non valido\n");
        ClearWinSock();
        return -1;
    }

    /* risoluzione DNS del nome host */
    struct hostent *h = gethostbyname(nomeHost);
    if (h == NULL) {
        ErrorHandler("Impossibile risolvere il nome dell'host\n");
        ClearWinSock();
        return -1;
    }

    struct sockaddr_in sad;
    memset(&sad, 0, sizeof(sad));
    sad.sin_family = AF_INET;
    memcpy(&sad.sin_addr, h->h_addr_list[0], h->h_length);
    sad.sin_port = htons((unsigned short)port);
    printf("Nome host %s risolto (DNS) nell'indirizzo IP %s\n", nomeHost, inet_ntoa(sad.sin_addr));

    int sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock < 0) {
        ErrorHandler("socket() failed\n");
        ClearWinSock();
        return -1;
    }

    char buf[BUFFERSIZE];
    struct sockaddr_in from;
    socklen_type fromLen;
    int n;

    /* 1) messaggio iniziale */
    char *msg = "[MSG]";
    if (sendto(sock, msg, (int)strlen(msg), 0, (struct sockaddr *)&sad, sizeof(sad)) != (int)strlen(msg)) {
        ErrorHandler("sendto() failed\n");
        closesocket(sock);
        ClearWinSock();
        return -1;
    }

    /* 4) ricezione di "OK" */
    fromLen = sizeof(from);
    n = recvfrom(sock, buf, BUFFERSIZE - 1, 0, (struct sockaddr *)&from, &fromLen);
    if (n < 0) {
        ErrorHandler("recvfrom() failed\n");
        closesocket(sock);
        ClearWinSock();
        return -1;
    }
    buf[n] = '\0';
    printf("%s\n", buf);

    /* 5-8) ciclo di invio stringhe finche' non si inserisce la stringa vuota */
    while (1) {
        char input[BUFFERSIZE];

        printf("Inserisci una stringa alfanumerica (vuota per uscire): ");
        if (!leggiRiga(input, sizeof(input)) || strlen(input) == 0) {
            break;
        }

        if (!alfanumerica(input)) {
            printf("Solo lettere e numeri, senza spazi\n");
            continue;
        }

        if (sendto(sock, input, (int)strlen(input), 0, (struct sockaddr *)&sad, sizeof(sad)) != (int)strlen(input)) {
            ErrorHandler("sendto() failed\n");
            break;
        }

        fromLen = sizeof(from);
        n = recvfrom(sock, buf, BUFFERSIZE - 1, 0, (struct sockaddr *)&from, &fromLen);
        if (n < 0) {
            ErrorHandler("recvfrom() failed\n");
            break;
        }
        buf[n] = '\0';
        printf("Stringa ricevuta dal server: %s\n", buf);

        /* 7) visualizza ogni vocale maiuscola ricevuta */
        printf("Vocali maiuscole ricevute: ");
        for (int i = 0; i < n; i++) {
            if (strchr("AEIOU", buf[i]) != NULL) {
                printf("%c ", buf[i]);
            }
        }
        printf("\n");
    }

    closesocket(sock);
    ClearWinSock();
    return 0;
}