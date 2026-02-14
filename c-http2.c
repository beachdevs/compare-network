#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>

int main(int argc, char *argv[]) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    double start = tv.tv_sec * 1000.0 + tv.tv_usec / 1000.0;
    
    system("curl -s --http2 -o /dev/null https://httpbin.org/get");
    
    gettimeofday(&tv, NULL);
    double duration = tv.tv_sec * 1000.0 + tv.tv_usec / 1000.0 - start;
    
    printf("%.0f\n", duration);
    return 0;
}
