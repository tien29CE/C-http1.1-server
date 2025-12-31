#pragma once
#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include "worker_thread.h"
#include <string>
#include <thread>
#include <map>
#include <vector>
#include <sys/epoll.h>
#include "tcp_socket.h"

class HttpServer {
public:
    HttpServer(int port, const std::string &root);
    void run();

private:
    int                             m_port;
    std::string                     m_root;
    std::vector<worker_thread_ptr>  m_workerThreads;
};

#endif