#include <iostream>
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <chrono>
#include <string>

namespace asio = boost::asio;
namespace ssl = boost::asio::ssl;
using tcp = asio::ip::tcp;

extern "C" __attribute__((visibility("default")))
double fetch_https_boost(void) {
    auto start = std::chrono::high_resolution_clock::now();
    
    try {
        asio::io_context io_context;
        
        ssl::context ssl_ctx(ssl::context::tlsv12_client);
        ssl_ctx.set_default_verify_paths();
        ssl_ctx.set_verify_mode(ssl::verify_none);
        
        ssl::stream<tcp::socket> ssl_socket(io_context, ssl_ctx);
        
        tcp::resolver resolver(io_context);
        auto endpoints = resolver.resolve("httpbin.org", "443");
        
        asio::connect(ssl_socket.lowest_layer(), endpoints);
        
        ssl_socket.handshake(ssl::stream_base::client);
        
        std::string request = "GET /get HTTP/1.1\r\n"
                             "Host: httpbin.org\r\n"
                             "Connection: close\r\n"
                             "\r\n";
        
        asio::write(ssl_socket, asio::buffer(request));
        
        asio::streambuf response;
        asio::read_until(ssl_socket, response, "\r\n\r\n");
        
        while (asio::read(ssl_socket, response, asio::transfer_at_least(1))) {}
        
        ssl_socket.shutdown();
    } catch (std::exception& e) {
        std::cerr << e.what() << std::endl;
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration<double, std::milli>(end - start).count();
    
    return duration;
}
