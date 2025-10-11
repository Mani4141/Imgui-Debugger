#pragma once
#include "Logger.h"

class LogPanel {
public:
    void Draw(bool* open = nullptr);

private:
    int  m_filter = 0; // 0=All, 1=Info+, 2=Warn+, 3=Error
    bool m_autoScroll = true;
    char m_search[128] = "";
};
