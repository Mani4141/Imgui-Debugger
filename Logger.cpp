#include "Logger.h"
#include <iomanip>
#include <sstream>
#include <filesystem>

std::mutex            Logger::s_mutex;
std::deque<LogEntry>  Logger::s_entries;
size_t                Logger::s_maxEntries = 2000;
std::ofstream         Logger::s_file;
bool                  Logger::s_initialized = false;

static const char* LevelToString(LogLevel l) {
    switch (l) { case LogLevel::Info: return "INFO";
                 case LogLevel::Warn: return "WARN";
                 case LogLevel::Error: return "ERROR"; }
    return "?";
}

void Logger::Init(const std::string& log_dir) {
    std::scoped_lock lk(s_mutex);
    if (s_initialized) return;

    namespace fs = std::filesystem;
    fs::create_directories(log_dir);

    auto now = std::chrono::system_clock::now();
    auto t   = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::ostringstream name;
    name << log_dir << "/log_"
         << std::put_time(&tm, "%Y%m%d_%H%M%S")
         << ".txt";

    s_file.open(name.str(), std::ios::out | std::ios::app);
    s_initialized = s_file.is_open();
    if (!s_initialized) return;

    s_file << "=== Log started at " << std::put_time(&tm, "%c") << " ===\n";
    s_file.flush();
}

void Logger::Shutdown() {
    std::scoped_lock lk(s_mutex);
    if (s_file.is_open()) {
        s_file << "=== Log end ===\n";
        s_file.flush();
        s_file.close();
    }
    s_initialized = false;
}

void Logger::SetMaxEntries(size_t n) {
    std::scoped_lock lk(s_mutex);
    s_maxEntries = n;
    while (s_entries.size() > s_maxEntries) s_entries.pop_front();
}

std::string Logger::FormatTime(const std::chrono::system_clock::time_point& tp) {
    auto t  = std::chrono::system_clock::to_time_t(tp);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(tp.time_since_epoch()) % 1000;
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%H:%M:%S") << '.'
        << std::setfill('0') << std::setw(3) << ms.count();
    return oss.str();
}

void Logger::Log(LogLevel level, const std::string& channel, const std::string& msg) {
    std::scoped_lock lk(s_mutex);
    LogEntry e{ std::chrono::system_clock::now(), level, channel, msg };
    s_entries.push_back(e);
    if (s_entries.size() > s_maxEntries) s_entries.pop_front();

    if (s_initialized && s_file.is_open()) {
        s_file << "[" << FormatTime(e.time) << "] "
               << "[" << LevelToString(level) << "] "
               << "[" << channel << "] "
               << e.text << '\n';
        s_file.flush();
    }
}

void Logger::Info (const std::string& c, const std::string& m) { Log(LogLevel::Info,  c, m); }
void Logger::Warn (const std::string& c, const std::string& m) { Log(LogLevel::Warn,  c, m); }
void Logger::Error(const std::string& c, const std::string& m) { Log(LogLevel::Error, c, m); }

std::deque<LogEntry> Logger::Snapshot() {
    std::scoped_lock lk(s_mutex);
    return s_entries; // copy
}

void Logger::Clear() {
    std::scoped_lock lk(s_mutex);
    s_entries.clear();
}
