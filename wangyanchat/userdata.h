#ifndef USERDATA_H
#define USERDATA_H
#include <QString>
#include <QJsonArray>
#include <memory>
#include <vector>

class SearchInfo{
public:
    SearchInfo(int uid, QString name, QString nick, QString desc, int sex);
    SearchInfo(int uid, QString name, QString nick, QString desc, int sex, QString icon);
    int _uid;
    QString _name;
    QString _nick;
    QString _desc;
    int _sex;
    QString _icon;
};

class AddFriendApply{
public :
    AddFriendApply(int from_uid, QString name, QString desc);
    AddFriendApply(int from_uid, QString name, QString desc, QString icon, QString nick, int sex);
    int _from_uid;
    QString _name;
    QString _desc;
    QString _icon;
    QString _nick;
    int _sex;
};

struct ApplyInfo{
    ApplyInfo(int uid, QString name, QString desc, QString icon,
              QString nick, int sex, int status):_uid(uid),_name(name),
        _desc(desc),_icon(icon),_nick(nick),_sex(sex),_status(status){}

    ApplyInfo(std::shared_ptr<AddFriendApply> apply):_uid(apply->_from_uid),
        _name(apply->_name),_desc(apply->_desc),_icon(apply->_icon),
        _nick(apply->_nick),_sex(apply->_sex),_status(0){}

    void SetIcon(QString head){
        _icon = head;
    }

    int _uid;
    QString _name;
    QString _desc;
    QString _icon;
    QString _nick;
    int _sex;
    int _status;

};

struct AuthInfo
{
    AuthInfo(int uid, QString name, QString desc, QString icon,
             QString nick, int sex):_uid(uid),_name(name),
        _desc(desc),_icon(icon),_nick(nick),_sex(sex) {}

    int _uid;
    QString _name;
    QString _desc;
    QString _icon;
    QString _nick;
    int _sex;
};

struct AuthRsp
{
    AuthRsp(int peer_uid, QString peer_name, QString peer_desc, QString peer_icon,
             QString peer_nick, int peer_sex):_uid(peer_uid),_name(peer_name),
        _desc(peer_desc),_icon(peer_icon),_nick(peer_nick),_sex(peer_sex) {}

    int _uid;
    QString _name;
    QString _desc;
    QString _icon;
    QString _nick;
    int _sex;
};

struct TextChatData;
struct UserInfo{
    UserInfo(int uid, QString name, QString desc, QString icon,
             QString nick, int sex):_uid(uid),_name(name),
        _desc(desc),_icon(icon),_nick(nick),_sex(sex) {}

    UserInfo(int uid, QString name, QString nick, QString icon, int sex):_uid(uid),
        _name(name), _nick(nick), _icon(icon), _sex(sex) {}

    UserInfo(std::shared_ptr<AuthInfo> auth):_uid(auth->_uid), _name(auth->_name),
        _nick(auth->_nick), _icon(auth->_icon), _sex(auth->_sex){}

    UserInfo(int uid, QString name, QString icon):_uid(uid),_name(name),
        _icon(icon), _nick(_name), _sex(0){}

    UserInfo(std::shared_ptr<AuthRsp> auth):_uid(auth->_uid), _name(auth->_name),
        _nick(auth->_nick), _icon(auth->_icon), _sex(auth->_sex){}

    int _uid;
    QString _name;
    QString _desc;
    QString _icon;
    QString _nick;
    int _sex;
};

struct FriendInfo : public UserInfo {
    FriendInfo(int uid, QString name, QString nick, QString icon,
               int sex, QString desc, QString back, QString last_msg=""):
        UserInfo(uid, name, desc, icon, nick, sex),
        _back(back),_last_msg(last_msg){}

    FriendInfo(std::shared_ptr<AuthInfo> auth_info):UserInfo(auth_info){}

    FriendInfo(std::shared_ptr<AuthRsp> auth_rsp):UserInfo(auth_rsp){}

    void AppendChatMsgs(const std::vector<std::shared_ptr<TextChatData>> text_vec);

    QString _back;
    QString _last_msg;
    std::vector<std::shared_ptr<TextChatData>> _chat_msgs;
};

struct TextChatData{
    TextChatData(QString msg_id, QString msg_content, int from_uid, int to_uid):
        _msg_id(msg_id), _msg_content(msg_content), _from_uid(from_uid), _to_uid(to_uid){}
    QString _msg_id;
    QString _msg_content;
    int _from_uid;
    int _to_uid;
};

struct TextChatMsg{
    TextChatMsg(int from_uid, int to_uid, QJsonArray array):_from_uid(from_uid), _to_uid(to_uid){
        for(QJsonValue obj : array){
            auto content = obj["content"].toString();
            auto msgid = obj["msgid"].toString();
            auto msg = std::make_shared<TextChatData>(msgid, content, from_uid, to_uid);
            _chat_msgs.push_back(msg);
        }
    }
    int _from_uid;
    int _to_uid;
    std::vector<std::shared_ptr<TextChatData>> _chat_msgs;
};

#endif // USERDATA_H
