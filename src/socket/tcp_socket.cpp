#include "tcp_socket.h"
#include <unistd.h>
#include <fcntl.h>
#include <arpa/inet.h>
#include <cstring>
#include <iostream>

#define MAX_BYTE_AT_ONCE    1u << 12

TcpSocket::TcpSocket()
    : m_fd(-1)
{}

TcpSocket::TcpSocket(int fd)
    : m_fd(fd)
{}

TcpSocket::~TcpSocket()
{
    if (m_fd != -1)
        close();
}

bool TcpSocket::create()
{
    this->m_fd = ::socket(AF_INET, SOCK_STREAM, 0);
    return this->m_fd != -1;
}

bool TcpSocket::setNonBlocking()
{
    int flags = fcntl(this->m_fd, F_GETFL, 0);
    return fcntl(this->m_fd, F_SETFL, flags | O_NONBLOCK) != -1;
}

bool TcpSocket::close()
{
    if (this->m_fd != -1) {
        ::close(m_fd);
        this->m_fd = -1;
    }
    return true;
}

ssize_t TcpSocket::send(const std::string &data)
{
    return ::send(m_fd, data.data(), data.size(), 0);
}

ssize_t TcpSocket::recv(std::string &buffer)
{
    char buf[MAX_BYTE_AT_ONCE];
    ssize_t n = ::recv(m_fd, buf, sizeof(buf), 0);
    if (n > 0) {
        buffer.assign(buf, buf + n);
    }
    return n;
}