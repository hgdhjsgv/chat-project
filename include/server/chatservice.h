#ifndef CHATSERVICE_H
#define CHATSERVICE_H

#include<muduo/net/TcpConnection.h>
#include<unordered_map>
#include<functional>
#include <muduo/base/Timestamp.h>
#include<nlohmann/json.hpp>
#include"usermodel.h"
#include<mutex>
#include"offlinemsgmodel.h"
#include"friendmodel.h"
#include"groupmodel.h"

using namespace std;
using namespace muduo;
using namespace muduo::net;
using json = nlohmann::json;

using MsgHandler = std::function<void(const TcpConnectionPtr& conn
	, json& js, Timestamp time)>;

//聊天服务器业务类
class ChatService
{
public:
	//获取单例对象的接口函数
	static ChatService* instance();

	//处理登录业务
	void login(const TcpConnectionPtr& conn, json& js, Timestamp time);

	//处理注册业务
	void reg(const TcpConnectionPtr& conn, json& js, Timestamp time);

	//获取消息对应的处理器
	MsgHandler getHandler(int msgid);

	//处理客户端异常退出
	void clientCloseException(const TcpConnectionPtr& conn);

	//服务器异常，重置登录信息
	void reset();

	//一对一聊天消息
	void oneChat(const TcpConnectionPtr& conn, json& js, Timestamp time);

	//添加好友
	void addFriend(const TcpConnectionPtr& conn, json& js, Timestamp time);

	//创建群组
	void createGroup(const TcpConnectionPtr& conn, json& js, Timestamp time);

	//加入群组
	void addGroup(const TcpConnectionPtr& conn, json& js, Timestamp time);

	//群组聊天
	void groupChat(const TcpConnectionPtr& conn, json& js, Timestamp time);

	//处理注销业务
	void loginout(const TcpConnectionPtr& conn, json& js, Timestamp time);
private:

	ChatService();


	//存储消息id和其他对应的业务处理方法
	std::unordered_map<int, MsgHandler>_msgHandlerMap;

	// 存储相应的通信连接
	unordered_map<int, TcpConnectionPtr> _userConnMap;

	// 定义互斥锁，保证_connMutex的线程安全
	mutex _connMutex;

	//数据操作类对象
	UserModel _userModel;
	OfflineMsgModel _offlineMsgModel;
	FriendModel _friendModel;
	GroupModel _groupModel;
};





#endif // !CHATSERVICE_H
