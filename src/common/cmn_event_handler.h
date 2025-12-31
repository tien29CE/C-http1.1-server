#pragma once
#include <memory>

class CmnEventHandler
{
public:
    CmnEventHandler() = default;
    virtual ~CmnEventHandler() = default;

    virtual void onEventCome(uint32_t in_event) = 0;
};

using cmn_event_handler_ptr  = std::shared_ptr<CmnEventHandler>;