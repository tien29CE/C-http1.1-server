#include "cmn_types.h"
#include "cmn_event_handler.h"
#include "tcp_socket.h"
#include <map>

#define MAX_EPOLL_EVENT 20000

class SocketQueue
{
public:
    SocketQueue() = default;
    ~SocketQueue() = default;

    void addHandlerPtrToQueue(FD fd, cmn_event_handler_ptr handler_ptr);
    void addSockPtrToQueue(FD fd, tcp_socket_ptr handler_ptr);
    void deleteFromQueue(FD fd);
    cmn_event_handler_ptr getHandler(FD fd);
    tcp_socket_ptr getSocketPtr(FD fd);
    size_t size();

private:
    std::map<FD, cmn_event_handler_ptr>   m_handlerPtrMap;
    std::map<FD, tcp_socket_ptr>          m_socketPtrMap;
};

using socket_queue_ptr = std::shared_ptr<SocketQueue>;