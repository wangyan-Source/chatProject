#pragma once
#include <string>
#include <fstream>
#include <mutex>
#include <cstdarg>
#include <thread>

enum LogLevel {
	LOG_LEVEL_DEBUG,   
	LOG_LEVEL_INFO,     
	LOG_LEVEL_WARN,     
	LOG_LEVEL_ERROR    
};

class LogSystem {
public:
	static LogSystem& GetInstance();
	void Init(const std::string& log_file = "server.log");
	void Log(LogLevel level, const char* file, int line, const char* format, ...);

private:
	LogSystem() = default;
	~LogSystem();
	std::string GetLevelStr(LogLevel level);
	std::string GetCurTime();

	std::mutex _mtx;
	std::ofstream _fout;
	bool _inited = false;
};

// 日志使用宏
#define LOG_DEBUG(fmt, ...) LogSystem::GetInstance().Log(LOG_LEVEL_DEBUG, __FILE__, __LINE__, fmt, __VA_ARGS__)
#define LOG_INFO(fmt, ...)  LogSystem::GetInstance().Log(LOG_LEVEL_INFO,  __FILE__, __LINE__, fmt, __VA_ARGS__)
#define LOG_WARN(fmt, ...)  LogSystem::GetInstance().Log(LOG_LEVEL_WARN,  __FILE__, __LINE__, fmt, __VA_ARGS__)
#define LOG_ERROR(fmt, ...) LogSystem::GetInstance().Log(LOG_LEVEL_ERROR, __FILE__, __LINE__, fmt, __VA_ARGS__)