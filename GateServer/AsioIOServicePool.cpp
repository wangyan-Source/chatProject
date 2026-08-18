#include "AsioIOServicePool.h"

AsioIOServicePool::AsioIOServicePool(std::size_t size):
	_ioService(size),_works(size),_nextIOService(0)
{
	for (std::size_t i = 0; i < size; i++)
		_works[i] = std::make_unique<Work>(_ioService[i].get_executor());

	for (std::size_t i = 0; i < _ioService.size(); i++)
		_threads.emplace_back([this, i]() {
		LOG_INFO("ASIO IO 线程 %d 启动", (int)i);
		_ioService[i].run();
		LOG_INFO("ASIO IO 线程 %d 退出", (int)i);
			});
	LOG_INFO("ASIO 线程池初始化完成，线程数：%d", (int)size);
}

AsioIOServicePool::~AsioIOServicePool()
{
	Stop();
}

boost::asio::io_context& AsioIOServicePool::GetIOService()
{
	auto& service = _ioService[_nextIOService++];
	if (_nextIOService == _ioService.size())
		_nextIOService = 0;

	return service;
}

void AsioIOServicePool::Stop()
{
	LOG_INFO("ASIO 线程池开始停止...");
	for (auto& work : _works) {
		//work->get_io_context().stop();
		work.reset();
	}

	for (auto& t : _threads)
		t.join();
	LOG_INFO("ASIO 线程池已全部停止");
}
