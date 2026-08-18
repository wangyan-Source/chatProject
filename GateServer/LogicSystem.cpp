#include "LogicSystem.h"
#include "HttpConnection.h"
#include "VerifyGrpcClient.h"
#include "RedisMgr.h"
#include "MysqlMgr.h"
#include "StatusGrpcClient.h"

bool LogicSystem::HandleGet(std::string path, std::shared_ptr<HttpConnection> con)
{
	if (_get_handlers.find(path) == _get_handlers.end()) {
		LOG_WARN("未找到路径：%s", path.c_str());
		return false;
	}

	LOG_INFO("处理请求：%s", path.c_str());
	_get_handlers[path](con);
	return true;
}

void LogicSystem::RegGet(std::string url, HttpHandler handler)
{
	_get_handlers.insert(std::make_pair(url, handler));
}

void LogicSystem::RegPost(std::string url, HttpHandler handler)
{
	_post_handlers.insert(std::make_pair(url, handler));
}

bool LogicSystem::HandlePost(std::string path, std::shared_ptr<HttpConnection> con)
{
	if (_post_handlers.find(path) == _post_handlers.end()) {
		LOG_WARN("未找到路径：%s", path.c_str());
		return false;
	}

	LOG_INFO("处理请求：%s", path.c_str());
	_post_handlers[path](con);
	return true;
}

LogicSystem::LogicSystem()
{
	RegGet("/get_test", [](std::shared_ptr<HttpConnection> connection) {
		beast::ostream(connection->_response.body()) << "receive ge_test req";
		LOG_INFO("收到 /get_test 请求");
		int i = 0;
		for (auto& elem : connection->_get_params) {
			i++;
			beast::ostream(connection->_response.body()) << " param " << i << " ,key is " << elem.first;
			beast::ostream(connection->_response.body()) << " param " << i <<
				" ,value is " << elem.second << std::endl;
			LOG_INFO("get_test 参数%d：key=%s，value=%s",
				i, elem.first.c_str(), elem.second.c_str());
		}
		LOG_INFO("/get_test 处理完成，共%d个参数", i);
		});

	RegPost("/get_varifycode", [](std::shared_ptr<HttpConnection> connection) {
		auto body_str = boost::beast::buffers_to_string(connection->_request.body().data());
		LOG_INFO("收到验证码请求，body：%s", body_str.c_str());
		connection->_response.set(http::field::content_type, "application/json");
		Json::Value root;
		Json::Reader reader;
		Json::Value  src_root;
		bool parse_success = reader.parse(body_str, src_root);
		if (!parse_success) {
			LOG_ERROR("JSON 解析失败！body=%s", body_str.c_str());
			root["error"] = ErrorCodes::Error_Json;
			std::string jsonstr = root.toStyledString();
			beast::ostream(connection->_response.body()) << jsonstr;
			return true; // 修复：返回bool
		}

		if (!src_root.isMember("email")) {
			LOG_ERROR("JSON 缺少 email 字段！body：%s", body_str.c_str());
			root["error"] = ErrorCodes::Error_Json;
			std::string jsonstr = root.toStyledString();
			beast::ostream(connection->_response.body()) << jsonstr;
			return true; // 修复：返回bool
		}

		auto email = src_root["email"].asString();
		LOG_INFO("验证码请求邮箱：%s", email.c_str());
		GetVarifyRsp rsp = VerifyGrpcClient::GetInstance()->GetVarifyCode(email);
		LOG_INFO("gRPC 调用 GetVarifyCode 完成，email=%s，error=%d", email.c_str(), rsp.error());
		if (rsp.error() != ErrorCodes::Success) {
			LOG_ERROR("验证码获取失败，error=%d", rsp.error());
			root["error"] = rsp.error();
			root["email"] = src_root["email"];
			root["msg"] = "验证码发送失败，请稍后重试";
		}
		else {
			LOG_INFO("验证码发送成功，email=%s", email.c_str());
			root["error"] = rsp.error();
			root["email"] = src_root["email"];
			root["msg"] = "验证码已发送至邮箱";
		}
		std::string jsonstr = root.toStyledString();
		LOG_INFO("返回响应：%s", jsonstr.c_str());
		beast::ostream(connection->_response.body()) << jsonstr;

		return true; 

		});

	
	RegPost("/user_register", [](std::shared_ptr<HttpConnection> connection) {
		auto body_str = boost::beast::buffers_to_string(connection->_request.body().data());
		LOG_INFO("收到用户注册请求，body：%s", body_str.c_str());
		
		connection->_response.set(http::field::content_type, "application/json");
		Json::Value root;
		Json::Reader reader;
		Json::Value src_root;
		bool parse_success = reader.parse(body_str, src_root);
		if (!parse_success) {
			LOG_ERROR("用户注册 JSON 解析失败！body=%s", body_str.c_str());
			root["error"] = ErrorCodes::Error_Json;
			
			std::string jsonstr = root.toStyledString();
			beast::ostream(connection->_response.body()) << jsonstr;
			return true;
		}

		auto email = src_root["email"].asString();
		auto name = src_root["user"].asString();
		auto pwd = src_root["passwd"].asString();
		auto confirm = src_root["confirm"].asString();
		LOG_INFO("注册参数：email=%s，user=%s", email.c_str(), name.c_str());

		if (pwd != confirm) {
			LOG_WARN("注册失败：密码与确认密码不一致，email=%s", email.c_str());
			root["error"] = ErrorCodes::PasswdErr;
			std::string jsonstr = root.toStyledString();
			beast::ostream(connection->_response.body()) << jsonstr;
			return true;
		}

		std::string varify_code;
		bool b_get_varify = RedisMgr::GetInstance()->Get(CODEPREFIX + src_root["email"].asString(), varify_code);
		if (!b_get_varify) {
			LOG_WARN("注册失败：验证码已过期，email=%s", email.c_str());
			root["error"] = ErrorCodes::VarifyExpired;
			std::string jsonstr = root.toStyledString();
			beast::ostream(connection->_response.body()) << jsonstr;
			return true;
		}

		if (varify_code != src_root["varifycode"].asString()) {
			LOG_WARN("注册失败：验证码错误，email=%s，输入验证码=%s", email.c_str(), src_root["varifycode"].asString().c_str());
			root["error"] = ErrorCodes::VarifyCodeErr;
			std::string jsonstr = root.toStyledString();
			beast::ostream(connection->_response.body()) << jsonstr;
			return true;
		}

		//查找数据库判断用户是否存在
		int uid = MysqlMgr::GetInstance()->RegUser(name, email, pwd);
		if (uid <= 0) {
			if (uid == 0) {
				// 用户名/邮箱已存在
				LOG_ERROR("注册失败：用户/邮箱已存在，name=%s，email=%s", name.c_str(), email.c_str());
				root["error"] = ErrorCodes::UserExist;
			}
			else {
				// 存储过程执行异常（返回-1）
				LOG_ERROR("注册失败：数据库执行异常，name=%s，email=%s", name.c_str(), email.c_str());
				root["error"] = ErrorCodes::DBError;
			}
			std::string jsonstr = root.toStyledString();
			beast::ostream(connection->_response.body()) << jsonstr;
			return true;
		}
		LOG_INFO("用户注册成功！uid=%d，email=%s，user=%s", uid, email.c_str(), name.c_str());

		root["error"] = 0;
		root["email"] = email;
		root["uid"] = uid;
		root["user"] = name;
		root["passwd"] = pwd;
		root["confirm"] = confirm;
		root["varifycode"] = src_root["varifycode"].asString();
		std::string jsonstr = root.toStyledString();
		beast::ostream(connection->_response.body()) << jsonstr;
		return true;
		});

	//重置回调逻辑
	RegPost("/reset_pwd", [](std::shared_ptr<HttpConnection> con) {
		auto body_str = boost::beast::buffers_to_string(con->_request.body().data());
		std::cout << "receive body is	" << body_str << std::endl;
		con->_response.set(http::field::content_type, "text/json");
		Json::Value root;
		Json::Reader reader;
		Json::Value src_root;
		bool parse_ssuccess = reader.parse(body_str, src_root);
		if (!parse_ssuccess) {
			std::cout << "Failed to parse Json data" << std::endl;
			root["error"] = ErrorCodes::Error_Json;
			std::string jsonstr = root.toStyledString();
			beast::ostream(con->_response.body()) << jsonstr;
			return true;
		}

		auto email = src_root["email"].asString();
		auto name = src_root["user"].asString();
		auto pwd = src_root["passwd"].asString();

		std::string varify_code;
		bool b_get_varify = RedisMgr::GetInstance()->Get(CODEPREFIX + src_root["email"].asString(), varify_code);
		if (!b_get_varify) {
			std::cout << "Get varify code expired" << std::endl;
			root["error"] = ErrorCodes::VarifyExpired;
			std::string jsonstr = root.toStyledString();
			beast::ostream(con->_response.body()) << jsonstr;
			return true;
		}
		if (varify_code != src_root["varifycode"].asString()) {
			std::cout << "varify code error" << std::endl;
			root["error"] = ErrorCodes::VarifyCodeErr;
			std::string jsonstr = root.toStyledString();
			beast::ostream(con->_response.body()) << jsonstr;
			return true;
		}

		bool email_valid = MysqlMgr::GetInstance()->CheckEmail(name, email);
		if (!email_valid) {
			std::cout << "user email not match" << std::endl;
			root["error"] = ErrorCodes::EmailNotMatch;
			std::string jsonstr = root.toStyledString();
			beast::ostream(con->_response.body()) << jsonstr;
			return true;
		}

		bool b_up = MysqlMgr::GetInstance()->UpdatePwd(name, pwd);
		if (!b_up) {
			std::cout << "update pwd failed" << std::endl;
			root["error"] = ErrorCodes::PasswdUpFailed;
			std::string jsonstr = root.toStyledString();
			beast::ostream(con->_response.body()) << jsonstr;
			return true;
		}

		std::cout << "successed to update passwd" << std::endl;
		root["error"] = 0;
		root["email"] = email;
		root["user"] = name;
		root["passwd"] = pwd;
		root["varifycode"] = src_root["varifycode"].asString();
		std::string jsonstr = root.toStyledString();
		beast::ostream(con->_response.body()) << jsonstr;
		return true;
		});

	//用户登录逻辑
	RegPost("/user_login", [](std::shared_ptr<HttpConnection> connection) {
		auto body_str = boost::beast::buffers_to_string(connection->_request.body().data());
		LOG_INFO("收到登录请求：%s", body_str.c_str());
		connection->_response.set(http::field::content_type, "text/json");
		Json::Value root;
		Json::Reader reader;
		Json::Value src_root;
		bool parse_success = reader.parse(body_str, src_root);
		if (!parse_success) {
			LOG_ERROR("JSON解析失败");
			root["error"] = ErrorCodes::Error_Json;
			std::string jsonstr = root.toStyledString();
			beast::ostream(connection->_response.body()) << jsonstr;
			return true;
		}
		auto email = src_root["email"].asString();
		auto pwd = src_root["passwd"].asString();
		LOG_DEBUG("登录参数：email=%s, pwd_len=%d", email.c_str(), (int)pwd.size());

		UserInfo userInfo;
		//查询数据库判断用户名和密码是否匹配
		bool pwd_valid = MysqlMgr::GetInstance()->CheckPwd(email, pwd, userInfo);
		if (!pwd_valid) {
			LOG_WARN("登录失败，密码或用户错误：user=%s", email.c_str());
			root["error"] = ErrorCodes::PasswdInvalid;
			std::string jsonstr = root.toStyledString();
			beast::ostream(connection->_response.body()) << jsonstr;
			return true;
		}
		LOG_INFO("用户校验通过，uid=%d", userInfo.uid);
		//查询StatusServer找到合适的连接
		auto reply = StatusGrpcClient::GetInstance()->GetChatServer(userInfo.uid);
		if (reply.error()) {
			LOG_ERROR("gRPC获取ChatServer失败，err_code=%d", reply.error());
			root["error"] = ErrorCodes::RPCGetFailed;
			std::string jsonstr = root.toStyledString();
			beast::ostream(connection->_response.body()) << jsonstr;
			return true;
		}
		LOG_INFO("登录成功，返回登录信息：uid=%d, email=%s", userInfo.uid, email.c_str());
		root["error"] = 0;
		root["email"] = email;
		root["uid"] = userInfo.uid;
		root["token"] = reply.token();
		root["host"] = reply.host();
		root["port"] = reply.port();
		
		std::string jsonstr = root.toStyledString();
		beast::ostream(connection->_response.body()) << jsonstr;
		return true;
		});
}