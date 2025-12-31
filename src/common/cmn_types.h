#include <sys/epoll.h>

#define FD_ALL_EVENT            (EPOLLIN | EPOLLOUT | EPOLLHUP | EPOLLERR | EPOLLET)
#define FD_READY_TO_BE_READ     EPOLLIN
#define FD_READY_TO_BE_WRITTEN  EPOLLOUT
#define FD_EDGE_TRIGGERED       EPOLLET
#define FD_SHOULD_BE_STOP       (EPOLLERR | EPOLLHUP)

using FD = int;