#include "VerifyGrpcClient.h"
#include "ConfigMgr.h"

RPConPool::RPConPool(std::size_t poolSize, std::string host, std::string port):
	poolSize_(poolSize),host_(host),port_(port),b_stop_(false)
{
	LOG_INFO("gRPC 连接池初始化，地址：%s:%s，连接数：%d",
		host.c_str(), port.c_str(), (int)poolSize);

	for (std::size_t i = 0; i < poolSize; ++i) {
		std::shared_ptr<Channel> channel = grpc::CreateChannel( host+":"+port ,
			grpc::InsecureChannelCredentials());
		connections_.push(VarifyService::NewStub(channel));
	}
	LOG_INFO("gRPC 连接池创建完成");
}

RPConPool::~RPConPool()
{
	std::lock_guard<std::mutex> lock(mutex_);
	Close();
	while (!connections_.empty()) {
		connections_.pop();
	}
	LOG_INFO("gRPC 连接池已销毁");
}

void RPConPool::Close() {
	LOG_INFO("gRPC 连接池开始关闭...");
	b_stop_ = true;
	cond_.notify_all();
	LOG_INFO("gRPC 连接池关闭完成");
}

std::unique_ptr<VarifyService::Stub> RPConPool::getConnection()
{
	std::unique_lock<std::mutex> lock(mutex_);
	cond_.wait(lock, [this]() {
		if (b_stop_) {
			return true;
		}
		return !connections_.empty();
		});

	if (b_stop_) {
		LOG_DEBUG("连接池已关闭，获取连接失败");
		return nullptr;
	}

	auto context = std::move(connections_.front());
	connections_.pop();
	LOG_DEBUG("获取 gRPC 连接成功，剩余连接：%d", (int)connections_.size());
	return context;
}

void RPConPool::returnConnection(std::unique_ptr<VarifyService::Stub> context)
{
	std::lock_guard<std::mutex> lock(mutex_);
	if (b_stop_) {
		LOG_DEBUG("连接池已关闭，无需归还连接");
		return;
	}

	connections_.push(std::move(context));
	LOG_DEBUG("归还 gRPC 连接成功，当前连接数：%d", (int)connections_.size());
	cond_.notify_one();
}

VerifyGrpcClient::VerifyGrpcClient() {
	auto& gCfgMgr = ConfigMgr::Inst();
	std::string host = gCfgMgr["VarifyServer"]["Host"];
	std::string port = gCfgMgr["VarifyServer"]["Port"];

	LOG_INFO("VerifyGrpcClient 加载配置：Host=%s, Port=%s", host.c_str(), port.c_str());

	pool_.reset(new RPConPool(5, host, port));
	LOG_INFO("VerifyGrpcClient 初始化完成");
}
