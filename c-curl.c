#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <curl/curl.h>

static double get_time_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000.0 + tv.tv_usec / 1000.0;
}

__attribute__((visibility("default")))
double fetch_and_time(void) {
    CURL *curl;
    CURLcode res;
    
    curl_global_init(CURL_GLOBAL_DEFAULT);
    
    double start = get_time_ms();
    
    curl = curl_easy_init();
    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, "https://httpbin.org/get");
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        
        res = curl_easy_perform(curl);
        
        curl_easy_cleanup(curl);
    }
    
    double duration = get_time_ms() - start;
    
    curl_global_cleanup();
    
    return duration;
}
