#pragma once
#include "const.h"

class RedisConPool {
public: 
	RedisConPool(size_t size, const char* host,int port, const char* pwd):pool_size_(size),host_(host),
		port_(port),b_stop_(false)
	{
		for (std::size_t i = 0; i < pool_size_; ++i) {
			auto* context = redisConnect(host, port);
			if (context == nullptr || context->err != 0) {
				if (context != nullptr) {
					redisFree(context);
				}
				continue;
			}

			auto reply = (redisReply*)redisCommand(context, "AUTH %s", pwd);
			if (reply->type == REDIS_REPLY_ERROR) {
				std::cout << "认证失败" << std::endl;
				freeReplyObject(reply);
				continue;
			}
			
			std::cout << "认证成功" << std::endl;
			freeReplyObject(reply);
			connections_.push(context);
		}
	}

	~RedisConPool() {
		std::lock_guard<std::mutex> lock(mutex_);
		while (!connections_.empty()) {
			redisFree(connections_.front());
			connections_.pop();
		}
	}

	redisContext* getConnection() {
		std::unique_lock<std::mutex> lock(mutex_);
		cond_.wait(lock, [this]{
			if (b_stop_) {
				return true;
			}
			return !connections_.empty();
			});

		if (b_stop_) {
			return nullptr;
		}

		auto connect = connections_.front();
		connections_.pop();
		return connect;
	}

	void returnConnection(redisContext* context) {
		std::lock_guard<std::mutex> lock(mutex_);
		if (b_stop_) {
			return;
		}
		connections_.push(context);
		cond_.notify_one();
	}

	void Close() {
		b_stop_ = true;
		cond_.notify_all();
	}

private:
	std::atomic<bool> b_stop_;
	std::size_t pool_size_;
	const char* host_;
	int port_;
	std::queue<redisContext*> connections_;
	std::mutex mutex_;
	std::condition_variable cond_;

};

class RedisMgr:public Singleton<RedisMgr>
{
	friend class Singleton<RedisMgr>;

public:
	~RedisMgr();
	
	bool Get(const std::string& key, std::string& value);
	bool Set(const std::string& key, const std::string& value);
	bool Auth(const std::string& passswd);
	bool LPush(const std::string& key, const std::string& value);
	bool LPop(const std::string& key, std::string& value);
	bool RPush(const std::string& key, const std::string& value);
	bool RPop(const std::string& key, std::string& value);
	bool HSet(const std::string& key, const std::string& hkey, const std::string& value);
	bool HSet(const char* key, const char* hkey, const char* hvalue, std::size_t hvaluelen);
	std::string HGet(const std::string& key, const std::string& hkey);
	bool Del(const std::string& key);
	bool ExistsKey(const std::string& key);
	void Close();

private:
	RedisMgr();

	std::unique_ptr<RedisConPool> con_pool_;

};

