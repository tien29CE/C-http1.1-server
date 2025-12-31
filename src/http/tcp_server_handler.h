#pragma once
#ifndef TCP_SERVER_HANDLER
#define TCP_SERVER_HANDLER

#include "cmn_types.h"
#include "cmn_event_handler.h"
#include <string>

class TcpServerHandler : public CmnEventHandler
{
public:
    TcpServerHandler(FD listen_fd, FD epoll_fd, const std::string root);
    ~TcpServerHandler() = default;
    void onEventCome(uint32_t in_event);

private:
    FD m_listenFd;
    FD m_epollFd;
    const std::string m_root;
};

#endif