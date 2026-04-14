#include "server.h"
#include "request_handler.h"
#include "logger.h"
#include "profiler.h"
#include "cache.h"
#include "thread_pool.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <poll.h>
#include <sys/epoll.h>
#include <errno.h>

#define MAX_CLIENTS 10000
#define EPOLL_EVENTS 10000

int server_fd;
int stop_server = 0;

void handle_sigint(int sig) {
    stop_server = 1;
}

void run_single_loop(int server_fd) {
    while (!stop_server) {
        int client_fd = accept_client(server_fd);
        if (client_fd < 0) continue;
        
        long long t_start = get_current_time_us();
        handle_request(client_fd);
        long long t_end = get_current_time_us();
        log_request_times(t_start, t_end);
    }
}

void run_pthread_loop(int server_fd) {
    init_thread_pool(8);
    while (!stop_server) {
        int client_fd = accept_client(server_fd);
        if (client_fd < 0) continue;
        enqueue_request(client_fd);
    }
    destroy_thread_pool();
}

void run_select_loop(int server_fd) {
    set_nonblocking(server_fd);
    fd_set readfds, activefds;
    FD_ZERO(&activefds);
    FD_SET(server_fd, &activefds);
    int max_fd = server_fd;

    while (!stop_server) {
        readfds = activefds;
        struct timeval tv = {1, 0};
        
        int activity = select(max_fd + 1, &readfds, NULL, NULL, &tv);
        if (activity <= 0) continue;

        for (int i = 0; i <= max_fd; i++) {
            if (FD_ISSET(i, &readfds)) {
                if (i == server_fd) {
                    while (1) {
                        int client_fd = accept_client(server_fd);
                        if (client_fd < 0) break;
                        set_nonblocking(client_fd);
                        if (client_fd < FD_SETSIZE) {
                            FD_SET(client_fd, &activefds);
                            if (client_fd > max_fd) max_fd = client_fd;
                        } else {
                            close(client_fd);
                        }
                    }
                } else {
                    long long t_start = get_current_time_us();
                    handle_request(i);
                    long long t_end = get_current_time_us();
                    log_request_times(t_start, t_end);
                    FD_CLR(i, &activefds);
                }
            }
        }
    }
}

void run_poll_loop(int server_fd) {
    set_nonblocking(server_fd);
    struct pollfd fds[MAX_CLIENTS];
    int nfds = 1;
    fds[0].fd = server_fd;
    fds[0].events = POLLIN;

    for(int i = 1; i < MAX_CLIENTS; i++) fds[i].fd = -1;

    while (!stop_server) {
        int poll_count = poll(fds, nfds, 1000);
        if (poll_count <= 0) continue;

        for (int i = 0; i < nfds; i++) {
            if (fds[i].fd == -1) continue;
            
            if (fds[i].revents & POLLIN) {
                if (fds[i].fd == server_fd) {
                    while (1) {
                        int client_fd = accept_client(server_fd);
                        if (client_fd < 0) break;
                        set_nonblocking(client_fd);
                        int added = 0;
                        for (int j = 1; j < MAX_CLIENTS; j++) {
                            if (fds[j].fd == -1) {
                                fds[j].fd = client_fd;
                                fds[j].events = POLLIN;
                                if (j >= nfds) nfds = j + 1;
                                added = 1;
                                break;
                            }
                        }
                        if (!added) close(client_fd);
                    }
                } else {
                    long long t_start = get_current_time_us();
                    handle_request(fds[i].fd);
                    long long t_end = get_current_time_us();
                    log_request_times(t_start, t_end);
                    fds[i].fd = -1;
                }
            }
        }
    }
}

void run_epoll_loop(int server_fd) {
    set_nonblocking(server_fd);
    int epoll_fd = epoll_create1(0);
    if (epoll_fd == -1) {
        perror("epoll_create1");
        return;
    }

    struct epoll_event event;
    struct epoll_event events[EPOLL_EVENTS];

    event.events = EPOLLIN;
    event.data.fd = server_fd;
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &event) == -1) {
        perror("epoll_ctl");
        return;
    }

    while (!stop_server) {
        int event_count = epoll_wait(epoll_fd, events, EPOLL_EVENTS, 1000);
        for (int i = 0; i < event_count; i++) {
            if (events[i].data.fd == server_fd) {
                while (1) {
                    int client_fd = accept_client(server_fd);
                    if (client_fd < 0) break;
                    set_nonblocking(client_fd);
                    event.events = EPOLLIN | EPOLLET;
                    event.data.fd = client_fd;
                    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &event);
                }
            } else {
                long long t_start = get_current_time_us();
                handle_request(events[i].data.fd);
                long long t_end = get_current_time_us();
                log_request_times(t_start, t_end);
            }
        }
    }
    close(epoll_fd);
}

int main(int argc, char *argv[]) {
    int port = 8080;
    char mode[32] = "single";
    int logging = 0;

    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "--port=", 7) == 0) {
            port = atoi(argv[i] + 7);
        } else if (strncmp(argv[i], "--mode=", 7) == 0) {
            strncpy(mode, argv[i] + 7, sizeof(mode) - 1);
        } else if (strcmp(argv[i], "--log") == 0) {
            logging = 1;
        } else if (argv[i][0] != '-') {
            port = atoi(argv[i]);
        }
    }

    set_logging(logging);
    init_cache("static/index.html");

    server_fd = create_server(port);
    printf("Server running on port %d with mode '%s' (Logging: %s)\n", 
            port, mode, logging ? "ON" : "OFF");

    struct sigaction sa;
    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0; // Explicitly NO SA_RESTART
    sigaction(SIGINT, &sa, NULL);

    start_timer("main");

    if (strcmp(mode, "single") == 0) {
        run_single_loop(server_fd);
    } else if (strcmp(mode, "pthread") == 0) {
        run_pthread_loop(server_fd);
    } else if (strcmp(mode, "select") == 0) {
        run_select_loop(server_fd);
    } else if (strcmp(mode, "poll") == 0) {
        run_poll_loop(server_fd);
    } else if (strcmp(mode, "epoll") == 0) {
        run_epoll_loop(server_fd);
    } else {
        printf("Unknown mode: %s. Using single.\n", mode);
        run_single_loop(server_fd);
    }

    end_timer("main");

    printf("\nShutting down...\n");
    close(server_fd);
    free_cache();

    print_summary();
    print_profiler_results();

    return 0;
}
