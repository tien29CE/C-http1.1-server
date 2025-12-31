#pragma once
#ifndef WORKER_THREAD
#define WORKER_THREAD

#include "tcp_socket_server.h"
#include <memory>
#include <unordered_map>
#include <thread>
#include "socket_queue.h"

class WorkerThread
{
public:
    WorkerThread(int port, const std::string &root, std::string thread_name);
    ~WorkerThread();
    
    void start();
    void stop();

    static socket_queue_ptr getSocketQueuePtr();
protected:
    void _preRun();
    void _run();

private:
    std::shared_ptr<TcpSocketServer>        m_listenSocket;
    std::unordered_map<FD, tcp_socket_ptr>  m_socketPtrMap;
    int                                     m_port;
    std::string                             m_root;
    std::jthread                            m_thread;
    std::string                             m_threadName;
    FD                                      m_epollFd;
};

using worker_thread_ptr = std::shared_ptr<WorkerThread>;

#endif