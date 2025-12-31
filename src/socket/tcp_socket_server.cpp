#include "tcp_socket_server.h"

TcpSocketServer::TcpSocketServer()
    : TcpSocket()
{}

TcpSocketServer::TcpSocketServer(int fd)
    : TcpSocket(fd)
{}

bool TcpSocketServer::bind(int port)
{
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    int opt = 1;
    setsockopt(this->getFd(), SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    setsockopt(this->getFd(), SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt));

    return ::bind(this->getFd(), (sockaddr*)&addr, sizeof(addr)) != -1;
}

bool TcpSocketServer::listen(int backlog)
{
    return ::listen(this->getFd(), backlog) != -1;
}

int TcpSocketServer::accept(sockaddr_in *client_addr)
{
    socklen_t len = sizeof(sockaddr_in);
    return ::accept4(this->getFd(), (sockaddr*)client_addr, &len, SOCK_NONBLOCK);
}