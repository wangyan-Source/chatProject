#ifndef USERMGR_H
#define USERMGR_H
#include <QObject>
#include <memory>
#include "singleton.h"
#include "userdata.h"
#include <vector>

class UserMgr:public QObject,public Singleton<UserMgr>,
                public std::enable_shared_from_this<UserMgr>
{
    Q_OBJECT
public:
    friend class Singleton<UserMgr>;
    ~UserMgr();
    void SetName(QString name);
    void SetUid(int uid);
    void SetToken(QString token);
    QString GetName();
    int GetUid();

    std::vector<std::shared_ptr<ApplyInfo>> GetApplyList();
    void AppendApplyList(QJsonArray jsonArray);
    void AddApplyList(std::shared_ptr<ApplyInfo> apply);
    bool AlreadyApply(int uid);

    std::shared_ptr<UserInfo> GetUserInfo();
    void SetUserInfo(std::shared_ptr<UserInfo> user_info);

    std::shared_ptr<FriendInfo> GetFriendById(int uid);
    std::vector<std::shared_ptr<FriendInfo>> GetFriendList();
    void AddFriend(std::shared_ptr<AuthInfo> auth_info);
    void AddFriend(std::shared_ptr<AuthRsp> auth_rsp);
    bool CheckFriendById(int uid);
    void AppendFriendList(QJsonArray jsonArray);
    void AppendFriendChatMsg(int friend_id, std::vector<std::shared_ptr<TextChatData>> msgs);

private:
    UserMgr();
    QString _name;
    QString _token;
    int _uid;
    std::shared_ptr<UserInfo> _user_info;
    std::vector<std::shared_ptr<ApplyInfo>> _apply_list;
    QMap<int, std::shared_ptr<FriendInfo>> _friend_list;
};

#endif // USERMGR_H
