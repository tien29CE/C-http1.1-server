#pragma once
#include <string>
#include <chrono>


namespace Utils
{
    uint64_t threadId();

    void setThreadName(const std::string &in_name);
    std::string getThreadName();

    int getLastErrorCode();
    std::string getLastErrorString(int in_error_code = Utils::getLastErrorCode());
}
