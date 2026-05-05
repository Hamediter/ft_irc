#ifndef COMMAND_HPP
# define COMMAND_HPP


#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <cstdlib>



class Server;
class Client;

class Command {

	public :

		static void execute(Server &serv, int _fd, std::string _line);
		static std::string get_time();

	private :

		static std::string trim(std::string _str);
		static std::vector<std::string> split(std::string _str);
		static void handleNick(Server &serv, int _fd, std::vector<std::string> &_args);
		static void handlePass(Server &serv, int _fd, std::vector<std::string> &_args);
		static void handleUser(Server &serv, int _fd, std::vector<std::string> &_args);
		static void handleJoin(Server &serv, int _fd, std::vector<std::string> &_args);
		static void handlePart(Server &serv, int _fd, std::vector<std::string> &_args);
		static void handleKick(Server &serv, int _fd, std::vector<std::string> &_args);
		static void handleTopic(Server &serv, int _fd, std::vector<std::string> &_args);
		static void handleInvite(Server &serv, int _fd, std::vector<std::string> &_args);
		static void handlePrivMsg(Server &serv, int _fd, std::vector<std::string> &_args);
		static void handleDcc(Server &serv, int _fd, std::vector<std::string> &_args);
		static void handleMode(Server &serv, int _fd, std::vector<std::string> &_args);
		static void handlePing(Server &serv, int _fd, std::vector<std::string> &_args);
		static void handleQuit(Server &serv, int _fd, std::vector<std::string> &_args);
		static void handleBot(Server &serv, int _fd, std::vector<std::string> &args);
		static void handleBotchannel(Server &serv, int _fd, std::vector<std::string> &args);
};

typedef void (*cmd_func)(Server &serv, int _fd, std::vector<std::string> &args);

struct s_command {

	std::string _name;
	cmd_func _function;
};


# endif