#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>

static double get_time_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000.0 + tv.tv_usec / 1000.0;
}

__attribute__((visibility("default")))
double fetch_http(void) {
    double start = get_time_ms();
    
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct hostent *server = gethostbyname("httpbin.org");
    if (server == NULL) {
        close(sock);
        return -1;
    }
    
    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    memcpy(&serv_addr.sin_addr.s_addr, server->h_addr, server->h_length);
    serv_addr.sin_port = htons(80);
    
    connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr));
    
    char *request = "GET /get HTTP/1.1\r\n"
                    "Host: httpbin.org\r\n"
                    "Connection: close\r\n"
                    "\r\n";
    
    send(sock, request, strlen(request), 0);
    
    char buffer[4096];
    while (recv(sock, buffer, sizeof(buffer) - 1, 0) > 0) {}
    
    double duration = get_time_ms() - start;
    
    close(sock);
    
    return duration;
}
