#ifndef SERVER_H
#define SERVER_H

int create_server(int port);
int accept_client(int server_fd);
void set_nonblocking(int fd);

#endif // SERVER_H
