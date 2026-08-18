#include "usermgr.h"
#include <QJsonArray>

UserMgr::~UserMgr()
{

}

void UserMgr::SetName(QString name)
{
    _name = name;
}

void UserMgr::SetUid(int uid)
{
    _uid = uid;
}

void UserMgr::SetToken(QString token)
{
    _token = token;
}


int UserMgr::GetUid()
{
    return _uid;
}

std::vector<std::shared_ptr<ApplyInfo> > UserMgr::GetApplyList()
{
    return _apply_list;
}

void UserMgr::AppendApplyList(QJsonArray jsonArray)
{
    for(QJsonValue obj : jsonArray){
        auto name = obj["name"].toString();
        auto uid = obj["uid"].toInt();
        auto icon = obj["icon"].toString();
        auto nick = obj["nick"].toString();
        auto sex = obj["sex"].toInt();
        auto desc = obj["desc"].toString();
        auto status = obj["status"].toInt();
        auto apply = std::make_shared<ApplyInfo>(uid, name, desc, icon, nick, sex, status);
        _apply_list.push_back(apply);
    }
}

void UserMgr::AddApplyList(std::shared_ptr<ApplyInfo> apply)
{
    _apply_list.push_back(apply);
}

bool UserMgr::AlreadyApply(int uid)
{
    for(auto & apply : _apply_list){
        if(apply->_uid == uid){
            return true;
        }
    }
    return false;
}

std::shared_ptr<UserInfo> UserMgr::GetUserInfo()
{
    return _user_info;
}

void UserMgr::SetUserInfo(std::shared_ptr<UserInfo> user_info)
{
    _user_info = user_info;
    _uid = user_info->_uid;
    _name = user_info->_name;
}

std::shared_ptr<FriendInfo> UserMgr::GetFriendById(int uid)
{
    auto find_iter = _friend_list.find(uid);
    if(find_iter == _friend_list.end()){
        return nullptr;
    }
    return *find_iter;
}

std::vector<std::shared_ptr<FriendInfo>> UserMgr::GetFriendList()
{
    std::vector<std::shared_ptr<FriendInfo>> friends;
    for (auto it = _friend_list.begin(); it != _friend_list.end(); ++it) {
        friends.push_back(it.value());
    }
    return friends;
}

void UserMgr::AddFriend(std::shared_ptr<AuthInfo> auth_info)
{
    auto friend_info = std::make_shared<FriendInfo>(auth_info);
    _friend_list.insert(friend_info->_uid, friend_info);
}

void UserMgr::AddFriend(std::shared_ptr<AuthRsp> auth_rsp)
{
    auto friend_info = std::make_shared<FriendInfo>(auth_rsp);
    _friend_list.insert(friend_info->_uid, friend_info);
}

bool UserMgr::CheckFriendById(int uid)
{
    auto find_iter = _friend_list.find(uid);
    if(find_iter == _friend_list.end()){
        return false;
    }
    return true;
}

void UserMgr::AppendFriendList(QJsonArray jsonArray)
{
    for(QJsonValue obj : jsonArray){
        auto name = obj["name"].toString();
        auto uid = obj["uid"].toInt();
        auto icon = obj["icon"].toString();
        auto nick = obj["nick"].toString();
        auto sex = obj["sex"].toInt();
        auto desc = obj["desc"].toString();
        auto back = obj["back"].toString();
        auto info = std::make_shared<FriendInfo>(uid, name, nick, icon, sex, desc, back);
        //解析登录时服务端下发的聊天历史
        QJsonValue chatVal = obj["chat_msgs"];
        if (!chatVal.isUndefined() && !chatVal.isNull()) {
            QJsonArray chatArray = chatVal.toArray();
            std::vector<std::shared_ptr<TextChatData>> msgs;
            for (QJsonValue chatObj : chatArray) {
                auto msgid = chatObj["msgid"].toString();
                auto content = chatObj["content"].toString();
                auto from_uid = chatObj["from_uid"].toInt();
                auto to_uid = chatObj["to_uid"].toInt();
                auto text_data = std::make_shared<TextChatData>(msgid, content, from_uid, to_uid);
                msgs.push_back(text_data);
            }
            info->AppendChatMsgs(msgs);
        }
        _friend_list.insert(uid, info);
    }
}

void UserMgr::AppendFriendChatMsg(int friend_id, std::vector<std::shared_ptr<TextChatData>> msgs)
{
    auto find_iter = _friend_list.find(friend_id);
    if(find_iter == _friend_list.end()){
        return;
    }
    (*find_iter)->AppendChatMsgs(msgs);
}

QString UserMgr::GetName()
{
    return _name;
}

UserMgr::UserMgr() {}
