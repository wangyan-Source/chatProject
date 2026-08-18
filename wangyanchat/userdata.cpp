#include "userdata.h"

SearchInfo::SearchInfo(int uid, QString name, QString nick, QString desc, int sex):
    _uid(uid),_name(name),_nick(nick),_desc(desc),_sex(sex)
{

}

SearchInfo::SearchInfo(int uid, QString name, QString nick, QString desc, int sex, QString icon):
    _uid(uid),_name(name),_nick(nick),_desc(desc),_sex(sex),_icon(icon)
{

}

AddFriendApply::AddFriendApply(int from_uid, QString name, QString desc):
    _from_uid(from_uid),_name(name),_desc(desc),_icon(""),_nick(name),_sex(0)
{

}

AddFriendApply::AddFriendApply(int from_uid, QString name, QString desc,
                               QString icon, QString nick, int sex):
    _from_uid(from_uid),_name(name),_desc(desc),_icon(icon),_nick(nick),_sex(sex)
{

}

void FriendInfo::AppendChatMsgs(const std::vector<std::shared_ptr<TextChatData>> text_vec)
{
    for(auto & msg : text_vec){
        _chat_msgs.push_back(msg);
    }
    if(!_chat_msgs.empty()){
        _last_msg = _chat_msgs.back()->_msg_content;
    }
}
