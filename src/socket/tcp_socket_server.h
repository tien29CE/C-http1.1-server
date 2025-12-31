#pragma once
#include "tcp_socket.h"

#define MAX_SIZE_WAITING_QUEUE  1u << 15

class TcpSocketServer : public TcpSocket
{
public:
    TcpSocketServer();
    explicit TcpSocketServer(int fd);
    virtual ~TcpSocketServer() = default;

    bool bind(int port);
    bool listen(int backlog = MAX_SIZE_WAITING_QUEUE);
    int accept(sockaddr_in *client_addr = nullptr);
};