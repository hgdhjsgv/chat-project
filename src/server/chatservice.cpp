#include"chatservice.h"
#include"public.h"
#include"usermodel.h"
#include"friendmodel.h"

#include<muduo/net/TcpConnection.h>
#include<unordered_map>
#include<functional>
#include<muduo/base/Logging.h>
#include<nlohmann/json.hpp>
#include <muduo/base/Timestamp.h>
#include<mutex>
#include<iostream>
#include<vector>

using namespace std;
using namespace muduo;
using namespace muduo::net;
using json = nlohmann::json;

//注册消息以及对应的Handler回调操作
ChatService::ChatService()
{
	_msgHandlerMap.insert({ LOGIN_MSG,
		std::bind(&ChatService::login, this, _1, _2, _3) });
	_msgHandlerMap.insert({ REG_MSG,
		std::bind(&ChatService::reg, this, _1, _2, _3) });
	_msgHandlerMap.insert({ ONE_CHAT_MSG,
		std::bind(&ChatService::oneChat, this, _1, _2, _3) });
	_msgHandlerMap.insert({ ADD_FRIEND_MSG,
		std::bind(&ChatService::addFriend, this, _1, _2, _3) });
	_msgHandlerMap.insert({ CREATE_GROUP_MSG,
	std::bind(&ChatService::createGroup, this, _1, _2, _3) });
	_msgHandlerMap.insert({ ADD_GROUP_MSG,
		std::bind(&ChatService::addGroup, this, _1, _2, _3) });
	_msgHandlerMap.insert({ GROUP_CHAT_MSG,
		std::bind(&ChatService::groupChat, this, _1, _2, _3) });
	_msgHandlerMap.insert({ LOGINOUT_MSG,
		std::bind(&ChatService::loginout, this, _1, _2, _3) });
}

//
ChatService* ChatService::instance()
{
	static ChatService service;
	return &service;
}

//处理登录业务
void ChatService::login(const TcpConnectionPtr& conn, json& js, Timestamp time)
{
	int id = js["id"].get<int>();
	//cout << "this is id..."<<id << endl;
	string pwd = js["password"];

	User user = _userModel.query(id);
	if (user.getId()!=-1&& user.getPwd() == pwd) {
		if (user.getState() == "online") {
			// 用户已存在，登录失败
			json response;
			response["msgid"] = LOGIN_MSG_ACK;
			response["errno"] = 2;
			response["errmsg"] = "this account is already logged in";
			conn->send(response.dump());
		}
		else {
			//登录成功
			{
				lock_guard<mutex> lock(_connMutex);
				_userConnMap.insert({ id, conn });
			}
			
			user.setState("online");
			_userModel.updateState(user);
			json response;
			response["msgid"] = LOGIN_MSG_ACK;
			response["errno"] = 0;
			response["id"] = user.getId();
			response["name"] = user.getName();

			//查询用户是否有离线消息
			vector<string> vec=_offlineMsgModel.query(id);
			if(!vec.empty())
			{
				response["offlinemsg"] = vec;
				_offlineMsgModel.remove(id);
			}
			//查询好友信息
			vector<User> userVec = _friendModel.query(id);
			vector<string> vec2;
			if (!userVec.empty())
			{
				for(User &user:userVec){
					json js;
					js["id"] = user.getId();
					js["name"] = user.getName();
					js["state"] = user.getState();
					vec2.push_back(js.dump());
				}
				response["friends"] = vec2;
			}
			//查询群组好友信息
			vector<Group> groupUserVec = _groupModel.queryGroups(id);
			if (!groupUserVec.empty())
			{
				vector<string> groupV;
				for (Group& group : groupUserVec) {
					json grpjson;
					grpjson["id"] = group.getId();
					grpjson["groupname"] = group.getName();
					grpjson["groupdesc"] = group.getDesc();
					vector<string> userV;
					for (GroupUser& user : group.getUsers()) {
						json js;
						js["id"] = user.getId();
						js["name"] = user.getName();
						js["state"] = user.getState();
						js["role"] = user.getRole();
						userV.push_back(js.dump());
					}
					grpjson["users"] = userV;
					groupV.push_back(grpjson.dump());
					
				}
				response["groups"] = groupV;
			}
			conn->send(response.dump());

		}
	}
	else
	{
		//登录失败，密码错误
		json response;
		response["msgid"] = LOGIN_MSG_ACK;
		response["errno"] = 1;
		response["errmsg"] = "account or password is incorrect";
		conn->send(response.dump());
	}



}

//处理注册业务
void ChatService::reg(const TcpConnectionPtr& conn, json& js, Timestamp time)
{
	string name = js["name"];
	string pwd = js["password"];
	User user;
	user.setName(name);
	user.setPwd(pwd);
	bool state = _userModel.insert(user);
	if (state)
	{
		//注册成功
		json response;
		response["msgid"] = REG_MSG_ACK;
		response["errno"] = 0;
		response["id"] = user.getId();
		conn->send(response.dump());

	}
	else
	{
		//注册失败
		json response;
		response["msgid"] = REG_MSG_ACK;
		response["errno"] = 1;
		response["id"] = user.getId();
		conn->send(response.dump());
	}

}

//获取对应的处理器
MsgHandler ChatService::getHandler(int msgid)
{
	//记录错误日志，msgid没有对应的事件处理回调
	auto it = _msgHandlerMap.find(msgid);
	if (it == _msgHandlerMap.end())
	{
		return [=](const TcpConnectionPtr& conn, json& js, Timestamp time) {
			LOG_ERROR << "msgid:" << msgid << " can not find handler!";
			};
	}
	else {
		return _msgHandlerMap[msgid];
	}
}

void ChatService::clientCloseException(const TcpConnectionPtr& conn)
{
	User user;
	{
		lock_guard<mutex> lock(_connMutex);
		for (auto it = _userConnMap.begin();
			it != _userConnMap.end(); it++) {
			if (it->second == conn) {
				user.setId(it->first);
				//从map表中删除用户连接信息
				_userConnMap.erase(it);
				break;
			}
		}
	}

	//更新用户的状态信息
	if(user.getId()!=-1){
		user.setState("offline");
		_userModel.updateState(user);
	}
}

void ChatService::reset()
{
	_userModel.resetState();
}

//一对一聊天业务
void ChatService::oneChat(const TcpConnectionPtr& conn, json& js, Timestamp time)
{
	int toid = js["toid"].get<int>();

	{
		lock_guard<mutex> lock(_connMutex);
		auto it = _userConnMap.find(toid);
		if (it != _userConnMap.end()) {
			//在线，推送消息
			it->second->send(js.dump());
			return;
		}
	}
	//离线消息
	_offlineMsgModel.insert(toid, js.dump());

}

//添加好友
void ChatService::addFriend(const TcpConnectionPtr& conn, json& js, Timestamp time)
{
	int userid = js["id"].get<int>();
	int friendid = js["friendid"].get<int>();
	_friendModel.insert(userid, friendid);
	
}

// 创建群组业务
void ChatService::createGroup(const TcpConnectionPtr& conn, json& js, Timestamp time)
{
	int userid = js["id"].get<int>();
	string name = js["groupname"];
	string desc = js["groupdesc"];

	// 存储新创建的群组信息
	Group group(-1, name, desc);
	if (_groupModel.createGroup(group))
	{
		// 存储群组创建人信息
		_groupModel.addGroup(userid, group.getId(), "creator");
	}
	else {
		cout << "fffffffffffff......." << endl;
	}
}

// 加入群组业务
void ChatService::addGroup(const TcpConnectionPtr& conn, json& js, Timestamp time)
{
	int userid = js["id"].get<int>();
	int groupid = js["groupid"].get<int>();
	_groupModel.addGroup(userid, groupid, "normal");
}


// 群组聊天业务
void ChatService::groupChat(const TcpConnectionPtr& conn, json& js, Timestamp time)
{
	int userid = js["id"].get<int>();
	int groupid = js["groupid"].get<int>();
	vector<int> useridVec = _groupModel.queryGroupUsers(userid, groupid);
	
	lock_guard<mutex> lock(_connMutex);
	for (int id : useridVec)
	{
		auto it = _userConnMap.find(id);
		if (it != _userConnMap.end())
		{
			// 转发群消息
			it->second->send(js.dump());
		}
		else
		{
			// 存储离线群消息
			_offlineMsgModel.insert(id, js.dump());
		}
	}
}
void ChatService::loginout(const TcpConnectionPtr& conn, json& js, Timestamp time)
{
	int userid = js["id"].get<int>();
	User user;
	user.setId(userid);
	{
		lock_guard<mutex> lock(_connMutex);
		auto it = _userConnMap.find(userid);
		if (it!=_userConnMap.end()) {
			_userConnMap.erase(it);
		}
	}
	user.setState("offline");
	_userModel.updateState(user);
}
//{"msgid":1,"id":1,"name":"zhangsan","password":"123456"}