#include "Logger.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
int main(){
 Logger::InitMemory();Logger::Clear();Logger::SetMaxEntries(100);
 std::vector<std::thread> threads;
 for(int i=0;i<4;i++)threads.emplace_back([i]{for(int j=0;j<250;j++)Logger::Info("WORKER","Job "+std::to_string(i));});
 for(auto& t:threads)t.join();
 LogView v;assert(Logger::ReadView(v));assert(v.total==1000&&v.evicted==900&&v.entries.size()==100);for(size_t i=1;i<v.entries.size();i++)assert(v.entries[i].sequence==v.entries[i-1].sequence+1);
 assert(!Logger::ReadView(v,v.revision));Logger::SetMaxEntries(3);assert(Logger::ReadView(v,v.revision));assert(v.evicted==997&&v.entries.size()==3);
 Logger::Warn("NET","Retry Timeout");Logger::Error("IO","Disk unavailable");Logger::ReadView(v);assert(Logger::Matches(v.entries[1],2,"TIMEOUT","net"));assert(!Logger::Matches(v.entries[1],3,"",""));assert(Logger::FormatLine(v.entries.back(),false)=="[ERROR] [IO] Disk unavailable");
 Logger::SetMaxEntries(0);Logger::Info("APP","Zero");Logger::ReadView(v);assert(v.entries.empty()&&v.evicted==v.total);
 Logger::Clear();Logger::SetMaxEntries(20);Logger::ReadView(v);assert(v.total==0&&v.evicted==0);
 namespace fs=std::filesystem;auto dir=fs::temp_directory_path()/("logger-v2-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 fs::create_directories(dir);{std::ofstream file(dir/"blocked");file<<"not a directory";}
 Logger::Init((dir/"blocked"/"logs").string());Logger::Info("APP","Still logging");Logger::ReadView(v);assert(!v.fileEnabled&&!v.fileError.empty()&&v.entries.size()==1);
 Logger::Init((dir/"logs").string());Logger::Info("APP","Persistent message");Logger::ReadView(v);assert(v.fileEnabled&&v.fileError.empty());Logger::Shutdown();
 bool found=false;for(auto& e:fs::directory_iterator(dir/"logs")){std::ifstream file(e.path());std::string s((std::istreambuf_iterator<char>(file)),{});found|=s.find("Persistent message")!=std::string::npos;}
 assert(found);fs::remove_all(dir);std::cout<<"Logger V2: concurrency, eviction, revision, filtering, zero capacity, file fallback and persistence passed.\n";
}
