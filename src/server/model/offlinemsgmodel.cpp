#include"offlinemsgmodel.h"
#include<vector>

using namespace std;

//存储用户的离线消息
void OfflineMsgModel::insert(int id, string msg)
{
	char sql[1024] = { 0 };
	sprintf(sql, "insert into offlinemessage(userId, message) values(%d,'%s')", id, msg.c_str());
	
	MySQL mysql;
	if (mysql.connect()) {
		mysql.update(sql);
	}
}

void OfflineMsgModel::remove(int id)
{
	char sql[1024] = { 0 };
	sprintf(sql, "delete from offlinemessage where userId=%d", id);

	MySQL mysql;
	if (mysql.connect()) {
		mysql.update(sql);
	}
}

vector<string> OfflineMsgModel::query(int id)
{
	char sql[1024] = { 0 };
	sprintf(sql, "select message from offlinemessage where userId =%d", id);
	MySQL mysql;
	vector<string> offlineMsg;
	if (mysql.connect()) {
		MYSQL_RES* res = mysql.query(sql);
		MYSQL_ROW row;
		if(res!=nullptr){
			while ((row = mysql_fetch_row(res)) != nullptr) {
				offlineMsg.push_back(row[0]);
			}
		}
		mysql_free_result(res);
	}
	
	return offlineMsg;
}
