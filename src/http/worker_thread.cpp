#include "worker_thread.h"
#include "http_event_handler.h"
#include "utils.h"
#include "cmn_types.h"
#include "tcp_server_handler.h"
#include <string>
#include <thread>
#include <iostream>
#include <map>
#include <string.h>

#define MAX_EPOLL_EVENT 20000
#define EVENT_TIME_OUT  1000

thread_local socket_queue_ptr socket_queue = nullptr;

WorkerThread::WorkerThread(int port, const std::string &root, std::string thread_name)
    : m_port(port)
    , m_root(root)
    , m_threadName(thread_name)
    , m_epollFd(epoll_create1(0))
{}

WorkerThread::~WorkerThread()
{
    this->m_listenSocket->close();
}

void WorkerThread::start()
{
    Utils::setThreadName(this->m_threadName);
    this->m_thread = std::jthread(&WorkerThread::_run, this);
}

void WorkerThread::stop()
{
    this->m_thread.get_stop_source().request_stop();
}

void WorkerThread::_preRun()
{
    this->m_listenSocket = std::make_shared<TcpSocketServer>();
    if (!this->m_listenSocket->create()) {
        std::cout << "Can not create fd at " << Utils::getThreadName() << "\n";
    }

    this->m_listenSocket->bind(this->m_port);
    this->m_listenSocket->listen();
    this->m_listenSocket->setNonBlocking();

    socket_queue = std::make_shared<SocketQueue>();

    socket_queue->addHandlerPtrToQueue(this->m_listenSocket->getFd(), std::make_shared<TcpServerHandler>(this->m_listenSocket->getFd(), this->m_epollFd, m_root));
    socket_queue->addSockPtrToQueue(this->m_listenSocket->getFd(), this->m_listenSocket);
    
    epoll_event ev{FD_READY_TO_BE_READ | FD_EDGE_TRIGGERED | FD_SHOULD_BE_STOP, {.fd = this->m_listenSocket->getFd()}};
    if (epoll_ctl(this->m_epollFd, EPOLL_CTL_ADD, this->m_listenSocket->getFd(), &ev) < 0) {
        std::cout << "Cannot add fd to epoll at " << Utils::getThreadName() << "\n";
    };
}

void WorkerThread::_run()
{
    this->_preRun();
    epoll_event events[MAX_EPOLL_EVENT];

    while (!this->m_thread.get_stop_token().stop_requested()) {
        int nf = epoll_wait(this->m_epollFd, events, MAX_EPOLL_EVENT, EVENT_TIME_OUT);
        for (int i = 0; i < nf; ++i) {
            int fd = events[i].data.fd;
            uint32_t event = events[i].events;

            if (event & FD_SHOULD_BE_STOP) {
                auto socket_ptr = socket_queue->getSocketPtr(fd);
                if (socket_ptr != nullptr) {
                    socket_ptr->close();
                }

                socket_queue->deleteFromQueue(fd);
                epoll_event ev = {FD_ALL_EVENT, {.fd = fd}};
                epoll_ctl(this->m_epollFd, EPOLL_CTL_DEL, fd, &ev);
                continue;
            }
            
            auto handler = socket_queue->getHandler(fd);
            if (handler == nullptr) {
                continue;
            }

            handler->onEventCome(events[i].events); 
        }
    }
}

socket_queue_ptr WorkerThread::getSocketQueuePtr()
{
    return socket_queue;
}