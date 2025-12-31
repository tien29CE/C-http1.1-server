#include "socket_queue.h"

void SocketQueue::addHandlerPtrToQueue(FD fd, cmn_event_handler_ptr handler_ptr)
{
    this->m_handlerPtrMap.insert(std::make_pair(fd, handler_ptr));
}

void SocketQueue::addSockPtrToQueue(FD fd, tcp_socket_ptr socket_ptr)
{
    this->m_socketPtrMap.insert(std::make_pair(fd, socket_ptr));
}

void SocketQueue::deleteFromQueue(FD fd)
{
    this->m_handlerPtrMap.erase(fd);
    this->m_socketPtrMap.erase(fd);
}

size_t SocketQueue::size()
{
    return this->m_handlerPtrMap.size();
}

cmn_event_handler_ptr SocketQueue::getHandler(FD fd)
{
    if (this->m_handlerPtrMap.find(fd) != this->m_handlerPtrMap.end()) {
        return this->m_handlerPtrMap[fd];
    }

    return nullptr;
}

tcp_socket_ptr SocketQueue::getSocketPtr(FD fd)
{
    if (m_socketPtrMap.find(fd) != m_socketPtrMap.end()) {
        return m_socketPtrMap[fd];
    }

    return nullptr;
}