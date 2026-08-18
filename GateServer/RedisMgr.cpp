#include "RedisMgr.h"
#include "ConfigMgr.h"

RedisMgr::~RedisMgr()
{
    Close();
}

bool RedisMgr::Get(const std::string& key, std::string& value)
{
    auto connect = con_pool_->getConnection();
    if (connect == nullptr) {
        LOG_ERROR("Redis获取连接失败，GET key=%s", key.c_str());
        return false;
    }
    LOG_INFO("Redis GET key=%s", key.c_str());
    auto reply = (redisReply*)redisCommand(connect, "GET %s", key.c_str());
    if (reply == NULL) {
        LOG_WARN("Redis GET key=%s 执行失败", key.c_str());
        freeReplyObject(reply);
        con_pool_->returnConnection(connect);
        return false;
    }
    if (reply->type != REDIS_REPLY_STRING) {
        LOG_WARN("Redis GET key=%s 无结果", key.c_str());
        freeReplyObject(reply);
        con_pool_->returnConnection(connect);
        return false;
    }
    
    value = reply->str;
    freeReplyObject(reply);

    LOG_INFO("Redis GET key=%s 成功，value=%s", key.c_str(), value.c_str());
    con_pool_->returnConnection(connect);
    return true;
}

bool RedisMgr::Set(const std::string& key, const std::string& value)
{
    auto connect = con_pool_->getConnection();
    if (connect == nullptr) {
        LOG_ERROR("Redis获取连接失败，SET key=%s", key.c_str());
        return false;
    }
    LOG_INFO("Redis SET key=%s, value=%s", key.c_str(), value.c_str());
    auto reply = (redisReply*)redisCommand(connect, "SET %s %s", key.c_str(), value.c_str());

    //如果返回NULL，则说明执行失败
    if (reply == NULL) {
        LOG_WARN("Redis SET 执行失败");
        freeReplyObject(reply);
        con_pool_->returnConnection(connect);
        return false;
    }

    //执行失败，释放连接
    if (!(reply->type == REDIS_REPLY_STATUS && (strcmp(reply->str, "OK") == 0
        || strcmp(reply->str, "ok") == 0))) {
        LOG_WARN("Redis SET 执行失败");
        freeReplyObject(reply);
        con_pool_->returnConnection(connect);
        return false;
    }

    //执行成功,释放redisCommand执行后返回的redisReply占用的内存
    freeReplyObject(reply);
    LOG_INFO("Redis SET 执行成功");
    con_pool_->returnConnection(connect);
    return true;
}

bool RedisMgr::Auth(const std::string& passswd)
{
    auto connect = con_pool_->getConnection();
    if (connect == nullptr) {
        LOG_ERROR("Redis Auth 获取连接失败");
        return false;
    }
    LOG_INFO("Redis 开始认证");
    auto reply = (redisReply*)redisCommand(connect, "AUTH %s", passswd.c_str());
    if (reply->type == REDIS_REPLY_ERROR) {
        //执行成功,释放redisCommand执行后返回的redisReply占用的内存
        LOG_ERROR("Redis 认证失败");
        freeReplyObject(reply);
        con_pool_->returnConnection(connect);
        return false;
    }

    //执行成功,释放redisCommand执行后返回的redisReply占用的内存
    LOG_INFO("Redis 认证成功");
    freeReplyObject(reply);
    con_pool_->returnConnection(connect);
    return true;
}

bool RedisMgr::LPush(const std::string& key, const std::string& value)
{
    auto connect = con_pool_->getConnection();
    if (connect == nullptr) {
        LOG_ERROR("Redis LPush 获取连接失败, key=%s", key.c_str());
        return false;
    }
    LOG_INFO("Redis LPUSH key=%s, value=%s", key.c_str(), value.c_str());
    auto reply = (redisReply*)redisCommand(connect, "LPUSH %s %s", key.c_str(), value.c_str());
    if (NULL == reply)
    {
        LOG_WARN("Redis LPUSH 执行失败, key=%s", key.c_str());
        freeReplyObject(reply);
        con_pool_->returnConnection(connect);
        return false;
    }
    if (reply->type != REDIS_REPLY_INTEGER || reply->integer <= 0) {
        LOG_WARN("Redis LPUSH 执行失败, key=%s", key.c_str());
        freeReplyObject(reply);
        con_pool_->returnConnection(connect);
        return false;
    }
    LOG_INFO("Redis LPUSH 执行成功, key=%s", key.c_str());
    freeReplyObject(reply);
    con_pool_->returnConnection(connect);
    return true;
}

bool RedisMgr::LPop(const std::string& key, std::string& value)
{
    auto connect = con_pool_->getConnection();
    if (connect == nullptr) {
        LOG_ERROR("Redis LPop 获取连接失败, key=%s", key.c_str());
        return false;
    }
    auto reply = (redisReply*)redisCommand(connect, "LPOP %s ", key.c_str());
    if (reply == nullptr || reply->type == REDIS_REPLY_NIL) {
        LOG_WARN("Redis LPOP 执行失败, key=%s", key.c_str());
        freeReplyObject(reply);
        con_pool_->returnConnection(connect);
        return false;
    }
    value = reply->str;
    LOG_INFO("Redis LPOP 成功, key=%s, value=%s", key.c_str(), value.c_str());
    freeReplyObject(reply);
    con_pool_->returnConnection(connect);
    return true;
}

bool RedisMgr::RPush(const std::string& key, const std::string& value)
{
    auto connect = con_pool_->getConnection();
    if (connect == nullptr) {
        LOG_ERROR("Redis RPush 获取连接失败, key=%s", key.c_str());
        return false;
    }
    LOG_INFO("Redis RPUSH key=%s, value=%s", key.c_str(), value.c_str());
    auto reply = (redisReply*)redisCommand(connect, "RPUSH %s %s", key.c_str(), value.c_str());
    if (NULL == reply)
    {
        LOG_WARN("Redis RPUSH 执行失败, key=%s", key.c_str());
        freeReplyObject(reply);
        con_pool_->returnConnection(connect);
        return false;
    }
    if (reply->type != REDIS_REPLY_INTEGER || reply->integer <= 0) {
        LOG_WARN("Redis RPUSH 执行失败, key=%s", key.c_str());
        freeReplyObject(reply);
        con_pool_->returnConnection(connect);
        return false;
    }
    LOG_INFO("Redis RPUSH 执行成功, key=%s", key.c_str());
    freeReplyObject(reply);
    con_pool_->returnConnection(connect);
    return true;
}

bool RedisMgr::RPop(const std::string& key, std::string& value)
{
    auto connect = con_pool_->getConnection();
    if (connect == nullptr) {
        LOG_ERROR("Redis RPop 获取连接失败, key=%s", key.c_str());
        return false;
    }
    LOG_INFO("Redis RPOP key=%s", key.c_str());
    auto reply = (redisReply*)redisCommand(connect, "RPOP %s ", key.c_str());
    if (reply == nullptr || reply->type == REDIS_REPLY_NIL) {
        LOG_WARN("Redis RPOP 执行失败, key=%s", key.c_str());
        freeReplyObject(reply);
        con_pool_->returnConnection(connect);
        return false;
    }
    value = reply->str;
    LOG_INFO("Redis RPOP 成功, key=%s, value=%s", key.c_str(), value.c_str());
    freeReplyObject(reply);
    con_pool_->returnConnection(connect);
    return true;
}

bool RedisMgr::HSet(const std::string& key, const std::string& hkey, const std::string& value)
{
    auto connect = con_pool_->getConnection();
    if (connect == nullptr) {
        LOG_ERROR("Redis HSet 获取连接失败, key=%s", key.c_str());
        return false;
    }
    LOG_INFO("Redis HSET key=%s, hkey=%s", key.c_str(), hkey.c_str());
    auto reply = (redisReply*)redisCommand(connect, "HSET %s %s %s", key.c_str(), hkey.c_str(), value.c_str());
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER) {
        LOG_WARN("Redis HSET 执行失败, key=%s", key.c_str());
        freeReplyObject(reply);
        con_pool_->returnConnection(connect);
        return false;
    }
    LOG_INFO("Redis HSET 执行成功, key=%s", key.c_str());
    freeReplyObject(reply);
    con_pool_->returnConnection(connect);
    return true;
}

bool RedisMgr::HSet(const char* key, const char* hkey, const char* hvalue, std::size_t hvaluelen)
{
    auto connect = con_pool_->getConnection();
    if (connect == nullptr) {
        LOG_ERROR("Redis HSet 获取连接失败, key=%s", key);
        return false;
    }
    
    LOG_INFO("Redis HSET key=%s, hkey=%s", key, hkey);
    const char* argv[4];
    size_t argvlen[4];
    argv[0] = "HSET";
    argvlen[0] = 4;
    argv[1] = key;
    argvlen[1] = strlen(key);
    argv[2] = hkey;
    argvlen[2] = strlen(hkey);
    argv[3] = hvalue;
    argvlen[3] = hvaluelen;
    auto reply = (redisReply*)redisCommandArgv(connect, 4, argv, argvlen);
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER) {
        LOG_WARN("Redis HSET 执行失败, key=%s", key);
        freeReplyObject(reply);
        con_pool_->returnConnection(connect);
        return false;
    }
    LOG_INFO("Redis HSET 执行成功, key=%s", key);
    freeReplyObject(reply);
    con_pool_->returnConnection(connect);
    return true;
}

std::string RedisMgr::HGet(const std::string& key, const std::string& hkey)
{
    auto connect = con_pool_->getConnection();
    if (connect == nullptr) {
        LOG_ERROR("Redis HGet 获取连接失败, key=%s", key.c_str());
        return "";
    }
    LOG_INFO("Redis HGET key=%s, hkey=%s", key.c_str(), hkey.c_str());
    const char* argv[3];
    size_t argvlen[3];
    argv[0] = "HGET";
    argvlen[0] = 4;
    argv[1] = key.c_str();
    argvlen[1] = key.length();
    argv[2] = hkey.c_str();
    argvlen[2] = hkey.length();
    auto reply = (redisReply*)redisCommandArgv(connect, 3, argv, argvlen);
    if (reply == nullptr || reply->type == REDIS_REPLY_NIL) {
        freeReplyObject(reply);
        LOG_WARN("Redis HGET 无数据, key=%s", key.c_str());
        con_pool_->returnConnection(connect);
        return "";
    }
    std::string value = reply->str;
    freeReplyObject(reply);
    LOG_INFO("Redis HGET 成功, key=%s, value=%s", key.c_str(), value.c_str());
    con_pool_->returnConnection(connect);
    return value;
}

bool RedisMgr::Del(const std::string& key)
{
    auto connect = con_pool_->getConnection();
    if (connect == nullptr) {
        LOG_ERROR("Redis Del 获取连接失败, key=%s", key.c_str());
        return false;
    }
    LOG_INFO("Redis DEL key=%s", key.c_str());
    auto reply = (redisReply*)redisCommand(connect, "DEL %s", key.c_str());
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER) {
        LOG_WARN("Redis DEL 执行失败, key=%s", key.c_str());
        freeReplyObject(reply);
        con_pool_->returnConnection(connect);
        return false;
    }
    LOG_INFO("Redis DEL 执行成功, key=%s", key.c_str());
    freeReplyObject(reply);
    con_pool_->returnConnection(connect);
    return true;
}

bool RedisMgr::ExistsKey(const std::string& key)
{
    auto connect = con_pool_->getConnection();
    if (connect == nullptr) {
        LOG_ERROR("Redis ExistsKey 获取连接失败, key=%s", key.c_str());
        return false;
    }
    LOG_INFO("Redis EXISTS key=%s", key.c_str());
    auto reply = (redisReply*)redisCommand(connect, "exists %s", key.c_str());
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER || reply->integer == 0) {
        LOG_WARN("Redis key 不存在, key=%s", key.c_str());
        freeReplyObject(reply);
        con_pool_->returnConnection(connect);
        return false;
    }
    LOG_INFO("Redis key 存在, key=%s", key.c_str());
    freeReplyObject(reply);
    con_pool_->returnConnection(connect);
    return true;
}

RedisMgr::RedisMgr()
{
    auto& gCfgMgr = ConfigMgr::Inst();
    auto host = gCfgMgr["Redis"]["Host"];
    auto port = gCfgMgr["Redis"]["Port"];
    auto pwd = gCfgMgr["Redis"]["Passwd"];
    LOG_INFO("Redis连接池初始化 host=%s, port=%s", host.c_str(), port.c_str());
    con_pool_.reset(new RedisConPool(5, host.c_str(), atoi(port.c_str()), pwd.c_str()));
}

void RedisMgr::Close()
{
    LOG_INFO("Redis 连接池关闭");
    con_pool_->Close();
}