#pragma once
#include "Logger.h"
class LogPanel {
public:
    void Draw(bool* open = nullptr);
private:
    int m_filter=0;
    bool m_autoScroll=true,m_pause=false,m_timestamps=true;
    char m_search[128]="",m_channel[64]="";
    LogView m_view;
    uint64_t m_revision=std::numeric_limits<uint64_t>::max();
};
