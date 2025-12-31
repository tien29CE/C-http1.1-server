#include "tcp_server_handler.h"
#include "cmn_types.h"
#include "utils.h"
#include "worker_thread.h"
#include "http_event_handler.h"
#include <netinet/in.h>
#include <iostream>
#include <string.h>

TcpServerHandler::TcpServerHandler(FD listen_fd, FD epoll_fd, const std::string root)
    : CmnEventHandler()
    , m_listenFd(listen_fd)
    , m_epollFd(epoll_fd)
    , m_root(root)
{}

void TcpServerHandler::onEventCome(uint32_t in_event)
{
    if (in_event & FD_READY_TO_BE_READ) {
        while (true) {
            sockaddr_in cli{};
            socklen_t clen = sizeof(cli);
            int cfd = ::accept4(this->m_listenFd, (sockaddr*)&cli, &clen, SOCK_NONBLOCK | SOCK_CLOEXEC);
            if (cfd < 0) {
                if (Utils::getLastErrorCode() == EAGAIN || Utils::getLastErrorCode() == EWOULDBLOCK) {
                    // no more connections pending, not an error in edge-triggered epoll
                    break;
                }
                std::cerr << "accept4() failed: " << Utils::getLastErrorString()
                        << " (Utils::getLastErrorCode()=" << Utils::getLastErrorCode() << ") at " << Utils::getThreadName() << "\n";
                return;
            }

            WorkerThread::getSocketQueuePtr()->addHandlerPtrToQueue(cfd, std::make_shared<HttpEventHandler>(cfd, this->m_root));
            WorkerThread::getSocketQueuePtr()->addSockPtrToQueue(cfd, std::make_shared<TcpSocket>(cfd));

            epoll_event ev = {FD_ALL_EVENT, {.fd = cfd}};
            epoll_ctl(this->m_epollFd, EPOLL_CTL_ADD, cfd, &ev);
        }
    }
}