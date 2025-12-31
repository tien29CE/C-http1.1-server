#pragma once
#include <string>
#include <netinet/in.h>
#include <memory>

class TcpSocket
{
public:
    TcpSocket();
    explicit TcpSocket(int fd);
    virtual ~TcpSocket();

    bool create();
    bool setNonBlocking();
    bool close();

    ssize_t send(const std::string &data);
    ssize_t recv(std::string &buffer);

    int getFd() const { return m_fd; }

private:
    int m_fd;
};

using tcp_socket_ptr = std::shared_ptr<TcpSocket>;