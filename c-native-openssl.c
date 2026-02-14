#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <openssl/ssl.h>
#include <openssl/err.h>

static double get_time_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000.0 + tv.tv_usec / 1000.0;
}

static void print_ssl_error(void) {
    unsigned long err;
    while ((err = ERR_get_error()) != 0) {
        char err_buf[256];
        ERR_error_string_n(err, err_buf, sizeof(err_buf));
        fprintf(stderr, "SSL error: %s\n", err_buf);
    }
}

__attribute__((visibility("default")))
double fetch_https_openssl(void) {
    double start = get_time_ms();
    
    SSL_library_init();
    SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
    if (!ctx) {
        print_ssl_error();
        return -1;
    }
    
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct hostent *server = gethostbyname("httpbin.org");
    if (server == NULL) {
        SSL_CTX_free(ctx);
        close(sock);
        return -1;
    }
    
    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    memcpy(&serv_addr.sin_addr.s_addr, server->h_addr, server->h_length);
    serv_addr.sin_port = htons(443);
    
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        SSL_CTX_free(ctx);
        close(sock);
        return -1;
    }
    
    SSL *ssl = SSL_new(ctx);
    SSL_set_fd(ssl, sock);
    
    if (SSL_connect(ssl) != 1) {
        print_ssl_error();
        SSL_free(ssl);
        SSL_CTX_free(ctx);
        close(sock);
        return -1;
    }
    
    char *request = "GET /get HTTP/1.1\r\n"
                    "Host: httpbin.org\r\n"
                    "Connection: close\r\n"
                    "\r\n";
    
    int written = SSL_write(ssl, request, strlen(request));
    if (written <= 0) {
        print_ssl_error();
    }
    
    char buffer[4096];
    int bytes;
    while ((bytes = SSL_read(ssl, buffer, sizeof(buffer) - 1)) > 0) {}
    
    double duration = get_time_ms() - start;
    
    SSL_shutdown(ssl);
    SSL_free(ssl);
    close(sock);
    SSL_CTX_free(ctx);
    
    return duration;
}
