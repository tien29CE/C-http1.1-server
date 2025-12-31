#include "http_server.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <iostream>
#include <fcntl.h>

HttpServer::HttpServer(int p, const std::string &r)
    : m_port(p)
    , m_root(r)
{}

void HttpServer::run() {
    unsigned cores = std::thread::hardware_concurrency();
    if (!cores) cores = 4;

    for (unsigned i = 0; i < cores; ++i) {
        auto worker = std::make_shared<WorkerThread>(this->m_port, this->m_root, "worker-" + std::to_string(i));
        worker->start();
        this->m_workerThreads.emplace_back(worker);
    }

    while (getchar() != 'q');

    for (auto &t : this->m_workerThreads) {
        t->stop();
    }
}
