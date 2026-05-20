#include"chatserver.h"
#include<iostream>
#include"chatservice.h"
#include<signal.h>

using namespace std;

void resetHandler(int)
{
	ChatService::instance()->reset();
	exit(0);
}

int main(int argc, char** argv)
{
	signal(SIGINT, resetHandler);

	if (argc < 3) {
		cerr << "command invalid example: ./ChatServer \
    127.0.0.1 8000" << endl;
		exit(-1);

	}
	char* ip = argv[1];
	uint16_t port = atoi(argv[2]);
	EventLoop loop;
	InetAddress addr(ip, port);
	ChatServer server(&loop, addr, "ChatServer");

	server.start();
	loop.loop();

	return 0;
}