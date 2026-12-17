#include "Logger.h"
#include <iomanip>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <system_error>

std::mutex            Logger::s_mutex;
std::deque<LogEntry>  Logger::s_entries;
size_t                Logger::s_maxEntries = 2000;
std::ofstream         Logger::s_file;
bool                  Logger::s_initialized = false;
uint64_t Logger::s_revision=0, Logger::s_sequence=0, Logger::s_total=0, Logger::s_evicted=0;
std::string Logger::s_fileError;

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
    s_fileError.clear();
    ++s_revision;
    std::error_code ec;
    fs::create_directories(log_dir,ec);
    if(ec){s_fileError="Cannot create log directory: "+ec.message();return;}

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

    s_file.clear();
    s_file.open(name.str(), std::ios::out | std::ios::app);
    s_initialized = s_file.is_open();
    if (!s_initialized) {s_fileError="Cannot open log file";return;}

    s_file << "=== Log started at " << std::put_time(&tm, "%c") << " ===\n";
    s_file.flush();
    if(!s_file){s_fileError="Cannot write log header";s_file.close();s_initialized=false;}
}

void Logger::InitMemory(){Shutdown();std::scoped_lock lk(s_mutex);s_fileError.clear();++s_revision;}

void Logger::Shutdown() {
    std::scoped_lock lk(s_mutex);
    if (s_file.is_open()) {
        s_file << "=== Log end ===\n";
        s_file.flush();
        s_file.close();
    }
    s_initialized = false;
    ++s_revision;
}

void Logger::SetMaxEntries(size_t n) {
    std::scoped_lock lk(s_mutex);
    s_maxEntries = n;
    while (s_entries.size() > s_maxEntries) {s_entries.pop_front();++s_evicted;}
    ++s_revision;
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
    LogEntry e{ std::chrono::system_clock::now(), level, channel, msg, ++s_sequence };
    ++s_total;++s_revision;
    s_entries.push_back(e);
    if (s_entries.size() > s_maxEntries) {s_entries.pop_front();++s_evicted;}

    if (s_initialized && s_file.is_open()) {
        s_file << "[" << FormatTime(e.time) << "] "
               << "[" << LevelToString(level) << "] "
               << "[" << channel << "] "
               << e.text << '\n';
        s_file.flush();
        if(!s_file){s_fileError="Log file write failed";s_file.close();s_initialized=false;}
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
    s_entries.clear();s_total=0;s_evicted=0;++s_revision;
}

bool Logger::ReadView(LogView& out,uint64_t previous){
    std::scoped_lock lk(s_mutex);
    if(previous==s_revision)return false;
    out.entries=s_entries;out.revision=s_revision;out.total=s_total;out.evicted=s_evicted;
    out.capacity=s_maxEntries;out.fileEnabled=s_initialized;out.fileError=s_fileError;return true;
}
static std::string Lower(std::string s){
    std::transform(s.begin(),s.end(),s.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});return s;
}
bool Logger::Matches(const LogEntry& e,int severity,const std::string& search,const std::string& channel){
    if(severity==1&&e.level!=LogLevel::Info)return false;
    if(severity==2&&e.level==LogLevel::Info)return false;
    if(severity==3&&e.level!=LogLevel::Error)return false;
    if(!channel.empty()&&Lower(e.channel)!=Lower(channel))return false;
    return search.empty()||Lower(e.channel+" "+e.text).find(Lower(search))!=std::string::npos;
}
std::string Logger::FormatLine(const LogEntry& e,bool timestamps){
    return (timestamps?"["+FormatTime(e.time)+"] ":"")+"["+LevelToString(e.level)+"] ["+e.channel+"] "+e.text;
}
