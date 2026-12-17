#pragma once
#include <chrono>
#include <deque>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>
#include <functional>
#include <cstdint>
#include <limits>

enum class LogLevel { Info, Warn, Error };

struct LogEntry {
    std::chrono::system_clock::time_point time;
    LogLevel level;
    std::string channel;   // e.g., "GAME", "AI", "NET"
    std::string text;
    uint64_t sequence = 0;
};

struct LogView {
    std::deque<LogEntry> entries;
    uint64_t revision=0, total=0, evicted=0;
    size_t capacity=0;
    bool fileEnabled=false;
    std::string fileError;
};

class Logger {
public:
    // Call once at startup. Creates logs/<timestamp>.txt
    static void Init(const std::string& log_dir = "logs");
    static void Shutdown();
    static void InitMemory(); // no filesystem sink
    static bool ReadView(LogView& out, uint64_t previous=std::numeric_limits<uint64_t>::max());
    static bool Matches(const LogEntry& e, int severity, const std::string& search, const std::string& channel="");
    static std::string FormatLine(const LogEntry& e, bool timestamps=true);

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
    static uint64_t s_revision, s_sequence, s_total, s_evicted;
    static std::string s_fileError;
};
