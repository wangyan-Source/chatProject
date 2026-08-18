#include "Log.h"
#include <ctime>
#include <iostream>

LogSystem::~LogSystem() {
	if (_fout.is_open()) {
		_fout.close();
	}
}

LogSystem& LogSystem::GetInstance() {
	static LogSystem instance;
	return instance;
}

void LogSystem::Init(const std::string& log_file) {
	std::lock_guard<std::mutex> lock(_mtx);
	if (_inited) return;

	_fout.open(log_file, std::ios::app | std::ios::out);
	if (_fout.is_open()) {
		_inited = true;
	}
}

std::string LogSystem::GetLevelStr(LogLevel level) {
	switch (level) {
	case LOG_LEVEL_DEBUG: return "DEBUG";
	case LOG_LEVEL_INFO:  return "INFO";
	case LOG_LEVEL_WARN:  return "WARN";
	case LOG_LEVEL_ERROR: return "ERROR";
	default: return "UNKNOWN";
	}
}

std::string LogSystem::GetCurTime() {
	/*time_t now = time(nullptr);
	char buf[64] = { 0 };
	strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime_s(&now));
	return buf;*/
	time_t now = time(nullptr);
	char buf[64] = { 0 };
	tm tm_info;  // 先定义 tm 结构体
	localtime_s(&tm_info, &now);  // 正确调用：先输出结构体，再时间指针
	strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm_info);  // 用 &tm_info 做参数
	return buf;
}

void LogSystem::Log(LogLevel level, const char* file, int line, const char* format, ...) {
	std::lock_guard<std::mutex> lock(_mtx);

	char buf[1024] = { 0 };
	va_list vl;
	va_start(vl, format);
	vsnprintf(buf, sizeof(buf), format, vl);
	va_end(vl);

	std::string log_str = "[" + GetCurTime() + "] "
		+ "[" + GetLevelStr(level) + "] "
		+ "[" + std::string(file) + ":" + std::to_string(line) + "] "
		+ buf;

	std::cout << log_str << std::endl;
	if (_fout.is_open()) {
		_fout << log_str << std::endl;
		_fout.flush();
	}
}