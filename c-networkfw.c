#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <Network/Network.h>
#include <dispatch/dispatch.h>

static double get_time_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000.0 + tv.tv_usec / 1000.0;
}

int main(int argc, char *argv[]) {
    double start = get_time_ms();
    
    nw_endpoint_t endpoint = nw_endpoint_create_host("httpbin.org", "443");
    
    nw_parameters_t params = nw_parameters_create_secure_tcp(
        NW_PARAMETERS_DEFAULT_CONFIGURATION,
        NW_PARAMETERS_DEFAULT_CONFIGURATION
    );
    
    nw_connection_t connection = nw_connection_create(endpoint, params);
    
    nw_release(endpoint);
    nw_release(params);
    
    dispatch_queue_t queue = dispatch_queue_create("benchmark", DISPATCH_QUEUE_SERIAL);
    nw_connection_set_queue(connection, queue);
    
    __block int done = 0;
    
    nw_connection_set_state_changed_handler(connection, ^(nw_connection_state_t state, nw_error_t error) {
        if (state == nw_connection_state_ready) {
            done = 1;
        } else if (state == nw_connection_state_failed || state == nw_connection_state_cancelled) {
            done = -1;
        }
    });
    
    nw_connection_start(connection);
    
    int timeout = 5000;
    int elapsed = 0;
    while (done == 0 && elapsed < timeout) {
        usleep(10000);
        elapsed += 10;
    }
    
    if (done == 1) {
        char *request = "GET /get HTTP/1.1\r\n"
                       "Host: httpbin.org\r\n"
                       "Connection: close\r\n"
                       "\r\n";
        
        dispatch_data_t request_data = dispatch_data_create(request, strlen(request), queue, DISPATCH_DATA_DESTRUCTOR_DEFAULT);
        
        nw_connection_send(connection, request_data, NW_CONNECTION_DEFAULT_MESSAGE_CONTEXT, true, ^(nw_error_t error) {});
        
        char buffer[4096];
        nw_connection_receive(connection, 1, 4096, ^(dispatch_data_t content, nw_content_context_t context, bool is_complete, nw_error_t error) {
            if (content) {
                size_t length = dispatch_data_get_size(content);
            }
            done = 2;
        });
        
        elapsed = 0;
        while (done < 2 && elapsed < timeout) {
            usleep(10000);
            elapsed += 10;
        }
    }
    
    double duration = get_time_ms() - start;
    
    nw_connection_cancel(connection);
    nw_release(connection);
    
    printf("%.0f\n", duration);
    return 0;
}
