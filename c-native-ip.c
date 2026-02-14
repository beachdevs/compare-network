#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <openssl/ssl.h>
#include <openssl/err.h>

static double get_time_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000.0 + tv.tv_usec / 1000.0;
}

__attribute__((visibility("default")))
double fetch_https_ip(void) {
    double start = get_time_ms();
    
    SSL_library_init();
    SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
    
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    
    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(443);
    inet_pton(AF_INET, "35.174.219.145", &serv_addr.sin_addr);
    
    connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr));
    
    SSL *ssl = SSL_new(ctx);
    SSL_set_fd(ssl, sock);
    
    SSL_connect(ssl);
    
    char *request = "GET /get HTTP/1.1\r\n"
                    "Host: httpbin.org\r\n"
                    "Connection: close\r\n"
                    "\r\n";
    
    SSL_write(ssl, request, strlen(request));
    
    char buffer[4096];
    while (SSL_read(ssl, buffer, sizeof(buffer) - 1) > 0) {}
    
    double duration = get_time_ms() - start;
    
    SSL_shutdown(ssl);
    SSL_free(ssl);
    close(sock);
    SSL_CTX_free(ctx);
    
    return duration;
}
