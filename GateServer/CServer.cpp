#include "CServer.h"
#include "HttpConnection.h"
#include "AsioIOServicePool.h"

CServer::CServer(boost::asio::io_context& ioc, unsigned short& port) :
	_ioc(ioc), _acceptor(ioc, tcp::endpoint(tcp::v4(), port))
{

}

void CServer::Start()
{
	auto self = shared_from_this();
	auto& io_context = AsioIOServicePool::GetInstance()->GetIOService();
	std::shared_ptr<HttpConnection> new_con = std::make_shared<HttpConnection>(io_context);
	_acceptor.async_accept(new_con->GetSocket(), [self, new_con](beast::error_code ec) {
		try {
			if (ec) {
				LOG_ERROR("客户端连接失败：%s", ec.message().c_str()); // ========== 日志系统新增 ==========
				self->Start();
				return;
			}

			LOG_INFO("新客户端连接成功"); // ========== 日志系统新增 ==========
			new_con->Start();
			self->Start();
		}
		catch (std::exception& e) {
			LOG_ERROR("连接异常：%s", e.what()); // ========== 日志系统新增 ==========
		}
		});
}
