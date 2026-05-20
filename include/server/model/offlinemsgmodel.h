#ifndef OFFLINEMSGMODEL_H
#define OFFLINEMSGMODEL_H

#include<vector>
#include<string>
#include<muduo/net/TcpConnection.h>
#include<unordered_map>
#include<functional>
#include <muduo/base/Timestamp.h>
#include<nlohmann/json.hpp>
#include<cstdio>
#include<db.h>

using namespace std;

class OfflineMsgModel
{
public:
	// 插入消息
	void insert(int id, string msg);
	
	//删除消息
	void remove(int id);

	//查询消息
	vector<string> query(int id);
private:

};










#endif 
