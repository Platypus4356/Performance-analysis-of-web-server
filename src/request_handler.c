#include "request_handler.h"
#include "cache.h"
#include "logger.h"
#include "profiler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <errno.h>

#define BUFFER_SIZE 4096

void handle_request(int client_fd) {
    start_timer("handle_request");
    
    char buffer[BUFFER_SIZE];
    ssize_t bytes_read = read(client_fd, buffer, sizeof(buffer) - 1);
    if (bytes_read <= 0) {
        if (bytes_read < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            // Ignored, simple protocol
        }
        close(client_fd);
        end_timer("handle_request");
        return;
    }
    
    start_timer("get_cached_response");
    const char *html_content = get_cached_response();
    end_timer("get_cached_response");

    if (!html_content) {
        html_content = "<html><body><h1>Internal Server Error</h1></body></html>";
    }

    char response[BUFFER_SIZE * 2];
    int response_len = snprintf(response, sizeof(response),
                                "HTTP/1.0 200 OK\r\n"
                                "Content-Type: text/html\r\n"
                                "Content-Length: %zu\r\n"
                                "Connection: close\r\n"
                                "\r\n"
                                "%s",
                                strlen(html_content), html_content);
    
    int total_written = 0;
    while (total_written < response_len) {
        ssize_t w = write(client_fd, response + total_written, response_len - total_written);
        if (w <= 0) {
            if (w < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
                usleep(50);
                continue;
            }
            break; 
        }
        total_written += w;
    }

    close(client_fd);
    end_timer("handle_request");
}
