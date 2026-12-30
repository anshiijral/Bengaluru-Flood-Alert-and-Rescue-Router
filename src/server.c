#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "server.h"
#include "api.h"

#define FIRST_PORT 8080
#define LAST_PORT 8090

static void sendAll(int client, const char *data, size_t length)
{
    ssize_t sent;

    while (length > 0) {
        sent = write(client, data, length);
        if (sent <= 0) {
            return;             /* browser closed the connection */
        }
        data += sent;
        length -= sent;
    }
}

static void sendReply(int client, int status, const char *type, const char *body, size_t length)
{
    char header[256];
    int size;

    size = snprintf(header, sizeof(header),
                    "HTTP/1.1 %d X\r\nContent-Type: %s\r\n"
                    "Content-Length: %lu\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n",
                    status, type, (unsigned long)length);
    sendAll(client, header, size);
    sendAll(client, body, length);
}

static const char *fileType(const char *name)
{
    const char *dot = strrchr(name, '.');

    if (dot == NULL) {
        return "text/plain";
    }
    if (strcmp(dot, ".html") == 0) {
        return "text/html; charset=utf-8";
    }
    if (strcmp(dot, ".css") == 0) {
        return "text/css; charset=utf-8";
    }
    if (strcmp(dot, ".js") == 0) {
        return "text/javascript; charset=utf-8";
    }
    if (strcmp(dot, ".woff2") == 0) {
        return "font/woff2";
    }
    return "text/plain; charset=utf-8";
}

/* Sends a file from the web folder. ".." is refused, so nothing
   outside that folder can be opened. */
static void sendFile(int client, const char *name)
{
    char path[256], *data;
    FILE *f;
    long size;

    if (strcmp(name, "/") == 0) {
        name = "/index.html";
    }
    if (strstr(name, "..") != NULL || strlen(name) > 200 || strrchr(name, '.') == NULL) {
        sendReply(client, 404, "text/plain", "Not found", 9);
        return;
    }
    snprintf(path, sizeof(path), "web%s", name);
    f = fopen(path, "rb");
    if (f == NULL) {
        sendReply(client, 404, "text/plain", "Not found", 9);
        return;
    }
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    rewind(f);
    data = malloc(size + 1);
    if (data != NULL) {
        size = fread(data, 1, size, f);
        sendReply(client, 200, fileType(name), data, size);
        free(data);
    }
    fclose(f);
}

/* Read one request, e.g. "GET /api/level?sensor=3&value=90 HTTP/1.1" */
static void handleClient(City *c, int client)
{
    char buffer[8192], address[1024], *query, *json;
    size_t length = 0;
    ssize_t got;
    int status;

    buffer[0] = '\0';
    while (length < sizeof(buffer) - 1 && strstr(buffer, "\r\n\r\n") == NULL) {
        got = read(client, buffer + length, sizeof(buffer) - 1 - length);
        if (got <= 0) {
            break;
        }
        length += got;
        buffer[length] = '\0';
    }
    if (sscanf(buffer, "GET %1023s", address) != 1) {
        return;
    }

    query = strchr(address, '?');       /* split path and query */
    if (query != NULL) {
        *query = '\0';
        query++;
    } else {
        query = address + strlen(address);
    }

    if (strncmp(address, "/api/", 5) == 0) {
        json = apiHandle(c, address, query, &status);
        sendReply(client, status, "application/json; charset=utf-8", json, strlen(json));
        free(json);
    } else {
        sendFile(client, address);
    }
}

int serverRun(City *c)
{
    int server, client, port, yes = 1, ready = 0;
    struct sockaddr_in address;
    struct timeval wait;

    signal(SIGPIPE, SIG_IGN);
    server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) {
        perror("socket");
        return 1;
    }
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);   /* this laptop only */
    for (port = FIRST_PORT; port <= LAST_PORT; port++) {
        address.sin_port = htons(port);
        if (bind(server, (struct sockaddr *)&address, sizeof(address)) == 0) {
            ready = 1;
            break;
        }
    }
    if (!ready || listen(server, 16) < 0) {
        printf("Could not start the website. Use the menu instead: ./flood menu\n");
        return 1;
    }

    printf("\n  WEBSITE READY: open http://127.0.0.1:%d\n", port);
    printf("  Press Control + C here to stop.\n\n");
    fflush(stdout);
#ifdef __APPLE__
    {
        char command[64];
        snprintf(command, sizeof(command), "open http://127.0.0.1:%d", port);
        if (system(command) != 0) {
            printf("  Open the address above in your browser.\n");
        }
    }
#endif

    while (1) {
        client = accept(server, NULL, NULL);
        if (client < 0) {
            continue;
        }
        wait.tv_sec = 0;                /* don't let an idle tab block us */
        wait.tv_usec = 150000;
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof(wait));
        handleClient(c, client);
        close(client);
    }
}
