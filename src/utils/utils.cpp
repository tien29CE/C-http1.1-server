#include "utils.h"
#include <thread>
#include <chrono>
#include <fcntl.h>
#include <arpa/inet.h>
#include <cstring>
#include <iostream>
#include <unistd.h>

namespace Utils
{
uint64_t threadId()
{
    return static_cast<uint64_t>(std::hash<std::jthread::id>{}(std::this_thread::get_id()));
}

void setThreadName(const std::string &in_name)
{
    auto sys_name = in_name + '\0';
    auto rc = pthread_setname_np(pthread_self(), sys_name.c_str());
    if (rc != 0) {
        pthread_setname_np(pthread_self(), "unknown-worker");
    }
}

std::string getThreadName()
{
    char name[16] = {'\0'};
    auto rc = pthread_getname_np(pthread_self(), name, sizeof(name));
    if (rc < 0) {
        return std::string();
    }

    return name;
}


int getLastErrorCode()
{
    return errno;
}

std::string getLastErrorString(int in_error_code)
{
    return std::string(strerror(in_error_code));
}
}
