#pragma once
#include <chrono>
#include <deque>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>
#include <functional>

enum class LogLevel { Info, Warn, Error };

struct LogEntry {
    std::chrono::system_clock::time_point time;
    LogLevel level;
    std::string channel;   // e.g., "GAME", "AI", "NET"
    std::string text;
};

class Logger {
public:
    // Call once at startup. Creates logs/<timestamp>.txt
    static void Init(const std::string& log_dir = "logs");
    static void Shutdown();

    static void SetMaxEntries(size_t n); // default 2000

    static void Info (const std::string& channel, const std::string& msg);
    static void Warn (const std::string& channel, const std::string& msg);
    static void Error(const std::string& channel, const std::string& msg);

    // Snapshot of current entries for UI rendering.
    static std::deque<LogEntry> Snapshot();

    static void Clear();

private:
    static void Log(LogLevel level, const std::string& channel, const std::string& msg);
    static std::string FormatTime(const std::chrono::system_clock::time_point& tp);

    static std::mutex              s_mutex;
    static std::deque<LogEntry>    s_entries;
    static size_t                  s_maxEntries;
    static std::ofstream           s_file;
    static bool                    s_initialized;
};
