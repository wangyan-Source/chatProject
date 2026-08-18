#include "MysqlDAO.h"
#include "ConfigMgr.h"

MysqlDAO::MysqlDAO()
{
	auto& cfg = ConfigMgr::Inst();
	const auto& host = cfg["Mysql"]["Host"];
	const auto& port = cfg["Mysql"]["Port"];
	const auto& pwd = cfg["Mysql"]["Passwd"];
	const auto& schema = cfg["Mysql"]["Schema"];
	const auto& user = cfg["Mysql"]["User"];
	pool_.reset(new MysqlPool(host + ":" + port, user, pwd, schema, 5));
	LOG_INFO("MySQL连接池初始化成功，host:%s, port:%s, db:%s",
		host.c_str(), port.c_str(), schema.c_str());
}

MysqlDAO::~MysqlDAO() {
	pool_->Close();
	LOG_INFO("MySQL连接池已关闭");
}

int MysqlDAO::RegUser(const std::string& name, const std::string& email, const std::string& pwd)
{
	LOG_DEBUG("开始注册用户：name=%s, email=%s", name.c_str(), email.c_str());
	auto con = pool_->getConnection();
	try {
		if (con == nullptr) {
			LOG_ERROR("获取MySQL连接失败");
			return false;
		}
		// 准备调用存储过程
		std::unique_ptr < sql::PreparedStatement > stmt(con->_con->prepareStatement("CALL reg_user(?,?,?,@result)"));
		// 设置输入参数
		stmt->setString(1, name);
		stmt->setString(2, email);
		stmt->setString(3, pwd);

		// 由于PreparedStatement不直接支持注册输出参数，我们需要使用会话变量或其他方法来获取输出参数的值

		  // 执行存储过程
		stmt->execute();
		// 如果存储过程设置了会话变量或有其他方式获取输出参数的值，你可以在这里执行SELECT查询来获取它们
	   // 例如，如果存储过程设置了一个会话变量@result来存储输出结果，可以这样获取：
		std::unique_ptr<sql::Statement> stmtResult(con->_con->createStatement());
		std::unique_ptr<sql::ResultSet> res(stmtResult->executeQuery("SELECT @result AS result"));
		if (res->next()) {
			int result = res->getInt("result");
			LOG_INFO("用户注册结果：name=%s, result=%d", name.c_str(), result);
			pool_->returnConnection(std::move(con));
			return result;
		}
		LOG_WARN("注册未返回结果：name=%s", name.c_str());
		pool_->returnConnection(std::move(con));
		return -1;
	}
	catch (sql::SQLException& e) {
		pool_->returnConnection(std::move(con));
		LOG_ERROR("RegUser SQL异常：%s, code=%d", e.what(), e.getErrorCode());
		return -1;
	}
}

//int MysqlDAO::RegUserTransaction(const std::string& name, const std::string& email, const std::string& pwd,
//	const std::string& icon)
//{
//	auto con = pool_->getConnection();
//	if (con == nullptr) {
//		return false;
//	}
//
//	Defer defer([this, &con] {
//		pool_->returnConnection(std::move(con));
//		});
//
//	try {
//		//开始事务
//		con->_con->setAutoCommit(false);
//		//执行第一个数据库操作，根据email查找用户
//			// 准备查询语句
//
//		std::unique_ptr<sql::PreparedStatement> pstmt_email(con->_con->prepareStatement("SELECT 1 FROM user WHERE email = ?"));
//
//		// 绑定参数
//		pstmt_email->setString(1, email);
//
//		// 执行查询
//		std::unique_ptr<sql::ResultSet> res_email(pstmt_email->executeQuery());
//
//		auto email_exist = res_email->next();
//		if (email_exist) {
//			con->_con->rollback();
//			std::cout << "email " << email << " exist";
//			return 0;
//		}
//
//		// 准备查询用户名是否重复
//		std::unique_ptr<sql::PreparedStatement> pstmt_name(con->_con->prepareStatement("SELECT 1 FROM user WHERE name = ?"));
//
//		// 绑定参数
//		pstmt_name->setString(1, name);
//
//		// 执行查询
//		std::unique_ptr<sql::ResultSet> res_name(pstmt_name->executeQuery());
//
//		auto name_exist = res_name->next();
//		if (name_exist) {
//			con->_con->rollback();
//			std::cout << "name " << name << " exist";
//			return 0;
//		}
//
//		// 准备更新用户id
//		std::unique_ptr<sql::PreparedStatement> pstmt_upid(con->_con->prepareStatement("UPDATE user_id SET id = id + 1"));
//
//		// 执行更新
//		pstmt_upid->executeUpdate();
//
//		// 获取更新后的 id 值
//		std::unique_ptr<sql::PreparedStatement> pstmt_uid(con->_con->prepareStatement("SELECT id FROM user_id"));
//		std::unique_ptr<sql::ResultSet> res_uid(pstmt_uid->executeQuery());
//		int newId = 0;
//		// 处理结果集
//		if (res_uid->next()) {
//			newId = res_uid->getInt("id");
//		}
//		else {
//			std::cout << "select id from user_id failed" << std::endl;
//			con->_con->rollback();
//			return -1;
//		}
//
//		// 插入user信息
//		std::unique_ptr<sql::PreparedStatement> pstmt_insert(con->_con->prepareStatement("INSERT INTO user (uid, name, email, pwd, nick, icon) "
//			"VALUES (?, ?, ?, ?,?,?)"));
//		pstmt_insert->setInt(1, newId);
//		pstmt_insert->setString(2, name);
//		pstmt_insert->setString(3, email);
//		pstmt_insert->setString(4, pwd);
//		pstmt_insert->setString(5, name);
//		pstmt_insert->setString(6, icon);
//		//执行插入
//		pstmt_insert->executeUpdate();
//		// 提交事务
//		con->_con->commit();
//		std::cout << "newuser insert into user success" << std::endl;
//		return newId;
//	}
//	catch (sql::SQLException& e) {
//		// 如果发生错误，回滚事务
//		if (con) {
//			con->_con->rollback();
//		}
//		std::cerr << "SQLException: " << e.what();
//		std::cerr << " (MySQL error code: " << e.getErrorCode();
//		std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
//		return -1;
//	}
//}

bool MysqlDAO::CheckEmail(const std::string& name, const std::string& email) {
	LOG_DEBUG("CheckEmail: name=%s, email=%s", name.c_str(), email.c_str());
	auto con = pool_->getConnection();
	try {
		if (con == nullptr) {
			LOG_ERROR("CheckEmail 获取连接失败");
			return false;
		}

		// 准备查询语句
		std::unique_ptr<sql::PreparedStatement> pstmt(con->_con->prepareStatement("SELECT email FROM user WHERE name = ?"));

		// 绑定参数
		pstmt->setString(1, name);

		// 执行查询
		std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());

		// 遍历结果集
		while (res->next()) {
			std::cout << "Check Email: " << res->getString("email") << std::endl;
			if (email != res->getString("email")) {
				LOG_DEBUG("传入email=%s", email.c_str());
				pool_->returnConnection(std::move(con));
				return false;
			}

			
			pool_->returnConnection(std::move(con));
			return true;
		}
		LOG_WARN("CheckEmail 未找到用户：name=%s", name.c_str());
		return false;
	}
	catch (sql::SQLException& e) {
		pool_->returnConnection(std::move(con));
		LOG_ERROR("CheckEmail 异常：%s", e.what());
		return false;
	}
}

bool MysqlDAO::UpdatePwd(const std::string& name, const std::string& newpwd) {
	LOG_INFO("开始重置密码：name=%s", name.c_str());
	auto con = pool_->getConnection();
	try {
		if (con == nullptr) {
			LOG_ERROR("UpdatePwd 获取连接失败");
			return false;
		}

		// 准备查询语句
		std::unique_ptr<sql::PreparedStatement> pstmt(con->_con->prepareStatement("UPDATE user SET pwd = ? WHERE name = ?"));

		// 绑定参数
		pstmt->setString(2, name);
		pstmt->setString(1, newpwd);

		// 执行更新
		int updateCount = pstmt->executeUpdate();

		LOG_INFO("重置密码成功，影响行数：%d", updateCount);
		pool_->returnConnection(std::move(con));
		return true;
	}
	catch (sql::SQLException& e) {
		pool_->returnConnection(std::move(con));
		LOG_ERROR("UpdatePwd 异常：%s", e.what());
		return false;
	}
}

bool MysqlDAO::CheckPwd(const std::string& email, const std::string& pwd, UserInfo& userInfo) {
	LOG_DEBUG("用户登录校验：email=%s", email.c_str());
	auto con = pool_->getConnection();
	if (con == nullptr) {
		LOG_ERROR("CheckPwd 获取MySQL连接失败");
		return false;
	}

	Defer defer([this, &con]() {

		pool_->returnConnection(std::move(con));
		});

	try {


		// 准备SQL语句
		std::unique_ptr<sql::PreparedStatement> pstmt(con->_con->prepareStatement("SELECT * FROM user WHERE email = ?"));
		pstmt->setString(1, email); // 将username替换为你要查询的用户名

		// 执行查询
		std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
		std::string origin_pwd = "";
		if (!res) {
			LOG_ERROR("【登录校验】ResultSet 结果集为空！email=%s", email.c_str());
		}
		// 遍历结果集
		while (res->next()) {
			LOG_DEBUG("查询到email匹配的数据，开始读取密码字段");
			origin_pwd = res->getString("pwd");
			break;
		}

		if (pwd != origin_pwd) {
			LOG_WARN("密码不匹配：email=%s", email.c_str());
			return false;
		}
		userInfo.name = res->getString("name");
		userInfo.email = res->getString("email");
		userInfo.uid = res->getInt("uid");
		userInfo.pwd = origin_pwd;
		LOG_INFO("用户登录成功：uid=%d, name=%s, email=%s",
			userInfo.uid, userInfo.name.c_str(), email.c_str());
		return true;
	}
	catch (sql::SQLException& e) {
		LOG_ERROR("CheckPwd SQL异常：%s, code=%d", e.what(), e.getErrorCode());
		return false;
	}
}

//bool MysqlDAO::TestProcedure(const std::string& email, int& uid, string& name) {
//	auto con = pool_->getConnection();
//	try {
//		if (con == nullptr) {
//			return false;
//		}
//
//		Defer defer([this, &con]() {
//			pool_->returnConnection(std::move(con));
//			});
//		// 准备调用存储过程
//		unique_ptr < sql::PreparedStatement > stmt(con->_con->prepareStatement("CALL test_procedure(?,@userId,@userName)"));
//		// 设置输入参数
//		stmt->setString(1, email);
//
//		// 由于PreparedStatement不直接支持注册输出参数，我们需要使用会话变量或其他方法来获取输出参数的值
//
//		  // 执行存储过程
//		stmt->execute();
//		// 如果存储过程设置了会话变量或有其他方式获取输出参数的值，你可以在这里执行SELECT查询来获取它们
//	   // 例如，如果存储过程设置了一个会话变量@result来存储输出结果，可以这样获取：
//		unique_ptr<sql::Statement> stmtResult(con->_con->createStatement());
//		unique_ptr<sql::ResultSet> res(stmtResult->executeQuery("SELECT @userId AS uid"));
//		if (!(res->next())) {
//			return false;
//		}
//
//		uid = res->getInt("uid");
//		cout << "uid: " << uid << endl;
//
//		stmtResult.reset(con->_con->createStatement());
//		res.reset(stmtResult->executeQuery("SELECT @userName AS name"));
//		if (!(res->next())) {
//			return false;
//		}
//
//		name = res->getString("name");
//		cout << "name: " << name << endl;
//		return true;
//
//	}
//	catch (sql::SQLException& e) {
//		std::cerr << "SQLException: " << e.what();
//		std::cerr << " (MySQL error code: " << e.getErrorCode();
//		std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
//		return false;
//	}
//}
