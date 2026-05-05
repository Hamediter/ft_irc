/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Command.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mbenzira <mbenzira@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/30 18:59:05 by aboutale          #+#    #+#             */
/*   Updated: 2026/04/20 18:49:43 by mbenzira         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */


#include "Command.hpp"
#include "Server.hpp"
#include "Client.hpp"
#include "Channel.hpp"
#include <cctype>
#include <ctime>
#include <cstdlib>

static bool isUnsignedNumber(const std::string &s)
{
	if (s.empty())
		return false;
	for (size_t i = 0; i < s.size(); i++)
	{
		if (!std::isdigit(static_cast<unsigned char>(s[i])))
			return false;
	}
	return true;
}


std::string Command::trim(std::string str) {

	size_t pos;
	size_t pos_end;

	pos = str.find_first_not_of(" \t\n\r");
	if (pos == std::string::npos){

		str = "";
		return(str);
	}
	pos_end = str.find_last_not_of(" \t\n\r");
	if( pos_end == std::string::npos) {

		str = "";
		return (str);
	}	
	return(str.substr(pos, (pos_end - pos +1 )));
}


std::vector<std::string> Command::split(std::string str){

	std::vector<std::string> command;

	std::stringstream ss(str);

	std::string word;

	while(ss >> word){

		command.push_back(word);
	}
	return (command);
}

static std::string buildReason(const std::vector<std::string> &args, size_t start_index, const std::string &default_reason)
{
	if (args.size() <= start_index)
		return default_reason;

	std::string reason = args[start_index];
	for (size_t i = start_index + 1; i < args.size(); i++)
		reason += " " + args[i];
	if (!reason.empty() && reason[0] == ':')
		reason.erase(0, 1);
	if (reason.empty())
		return default_reason;
	return reason;
}

static bool ensureRegistered(Server &serv, int _fd, Client *client)
{
	if (!client || !client->isRegistered())
	{
		std::string nick = "*";
		if (client && !client->getNickname().empty())
			nick = client->getNickname();
		serv.send_response(_fd, ":localhost 451 " + nick + " :You have not registered\r\n");
		return false;
	}
	return true;
}


void Command::execute(Server &serv, int _fd, std::string line) {


	std::string cleaned = trim(line);

	std::vector<std::string> args = split(cleaned);
	if (args.empty())
		return;
	for (size_t i = 0; i < args.size(); i++) {
		std::cout << "Arg[" << i << "] : [" << args[i] << "]" << std::endl;
	}
	static const s_command cmds[]= {
			{"NICK" , &Command::handleNick},
			{"PASS", &Command::handlePass} ,
			{"USER", &Command::handleUser} ,
			{"JOIN", &Command::handleJoin} ,
			{"PART", &Command::handlePart} ,
			{"KICK", &Command::handleKick} ,
			{"TOPIC", &Command::handleTopic} ,
			{"INVITE", &Command::handleInvite} ,
			{"PRIVMSG", &Command::handlePrivMsg},
			{"DCC", &Command::handleDcc},
			{"MODE", &Command::handleMode} ,
			{"PING", &Command::handlePing} ,
			{"QUIT" , &Command::handleQuit},
			{"nick" , &Command::handleNick},
			{"pass", &Command::handlePass} ,
			{"user", &Command::handleUser} ,
			{"join", &Command::handleJoin} ,
			{"part", &Command::handlePart} ,
			{"kick", &Command::handleKick} ,
			{"topic", &Command::handleTopic} ,
			{"invite", &Command::handleInvite} ,
			{"privmsg", &Command::handlePrivMsg},
			{"dcc", &Command::handleDcc},
			{"mode", &Command::handleMode} ,
			{"ping", &Command::handlePing} ,
			{"quit" , &Command::handleQuit}

	};
	for (size_t i = 0; i < sizeof(cmds) / sizeof(s_command); i++) {
        if (args[0] == cmds[i]._name)
		{
            (cmds[i]._function)(serv, _fd, args);
            return ; 
        }
	}
	Client *user = serv.get_client(_fd);
	std::string nick = "*";
	if (user && !user->getNickname().empty())
		nick = user->getNickname();
	serv.send_response(_fd, ":localhost 421 " + nick + " " + args[0] + " :Unknown command\r\n");
	return;
}


void Command::handlePrivMsg(Server &serv, int _fd, std::vector<std::string> &args)
{
	Client *sender = serv.get_client(_fd);
	if (!ensureRegistered(serv, _fd, sender))
		return;
	if (args.size() < 3)
	{
		serv.send_response(_fd, ":localhost 411 " + sender->getNickname() + " :No recipient given\r\n");
		return;
	}
	std::string target = args[1];
	std::string message = args[2];

	for (size_t i = 3; i < args.size(); i++)
		message += " " + args[i];

	if (message[0] == ':')
		message.erase(0, 1);

	if (target.empty())
	{
		serv.send_response(_fd, ":localhost 411 " + sender->getNickname() + " :No recipient given\r\n");
		return;
	}
	if (message.empty())
	{
		serv.send_response(_fd, ":localhost 412 " + sender->getNickname() + " :No text to send\r\n");
		return;
	}
	if (target == "Bobot") {

		handleBot(serv, _fd, args);
		return;

	}

	if (target[0] == '#')
	{
		Channel *chan = serv.getChannel(target);
		if (!chan)
		{
			serv.send_response(_fd, ":localhost 401 " + sender->getNickname() + " " + target + " :No such nick/channel\r\n");
			return;
		}
		if (!chan->isMember(_fd))
		{
			serv.send_response(_fd, ":localhost 404 " + sender->getNickname() + " " + target + " :Cannot send to channel\r\n");
			return;
		}

		std::string forbiddenWords[] = {"fuck", "tg", "bitch", "connard"};
		bool hasForbiddenWord = false;
		for (size_t i = 0; i < sizeof(forbiddenWords) / sizeof(forbiddenWords[0]); i++) {
			if (message.find(forbiddenWords[i]) != std::string::npos) {
				hasForbiddenWord = true;
				break;
			}
		}

		if (hasForbiddenWord) {
			std::string reason = "Auto-kick by Bobot: Forbidden word detected";
			std::string kick_msg = ":Bobot!bot@localhost KICK " + target + " " + sender->getNickname() + " :" + reason + "\r\n";
			chan->broadcast(kick_msg, -1, serv);
			chan->removeMember(_fd);
			if (chan->getMemberCount() == 0)
				serv.deleteChannel(target);
			return;
		}

		if (message.find("Bobot") != std::string::npos || message.find("!time") != std::string::npos || message.find("!joke") != std::string::npos) {
			handleBotchannel(serv, _fd, args);
		}
		std::string msg = ":" + sender->getNickname() + "!" + sender->getUsername() + "@localhost PRIVMSG " + target + " :" + message + "\r\n";
		chan->broadcast(msg, _fd, serv);
	}
	else
	{
		Client *recipient = serv.get_client_by_nickname(target);
		if (!recipient)
		{
			serv.send_response(_fd, ":localhost 401 " + sender->getNickname() + " " + target + " :No such nick/channel\r\n");
			return;
		}
		recipient->getWriteBuffer() += ":" + sender->getNickname() + "!" + sender->getUsername() + "@localhost PRIVMSG " + target + " :" + message + "\r\n";
	}
}

void Command::handleDcc(Server &serv, int _fd, std::vector<std::string> &args)
{
	Client *sender = serv.get_client(_fd);
	if (!ensureRegistered(serv, _fd, sender))
		return;
	if (args.size() < 7)
	{
		serv.send_response(_fd, ":localhost 461 " + sender->getNickname() + " DCC :Need more params (DCC <nick> SEND <file> <ip> <port> <size>)\r\n");
		return;
	}
	std::string target_nick = args[1];
	std::string dcc_type = args[2];
	if (dcc_type != "SEND")
	{
		serv.send_response(_fd, ":localhost 501 " + sender->getNickname() + " DCC :Only SEND is supported\r\n");
		return;
	}
	std::string filename = args[3];
	std::string ip = args[4];
	std::string port = args[5];
	std::string size = args[6];

	if (!isUnsignedNumber(ip) || !isUnsignedNumber(port) || !isUnsignedNumber(size))
	{
		serv.send_response(_fd, ":localhost 501 " + sender->getNickname() + " DCC :Invalid SEND arguments\r\n");
		return;
	}

	Client *recipient = serv.get_client_by_nickname(target_nick);
	if (!recipient)
	{
		serv.send_response(_fd, ":localhost 401 " + sender->getNickname() + " " + target_nick + " :No such nick/channel\r\n");
		return;
	}

	std::string ctcp = "\001DCC SEND " + filename + " " + ip + " " + port + " " + size + "\001";
	recipient->getWriteBuffer() += ":" + sender->getNickname() + " PRIVMSG " + recipient->getNickname() + " :" + ctcp + "\r\n";
	serv.send_response(_fd, ":localhost NOTICE " + sender->getNickname() + " :DCC SEND offer forwarded to " + recipient->getNickname() + "\r\n");
}


void Command::handleNick(Server &serv, int _fd, std::vector<std::string> &args) {

	Client *curr_client = serv.get_client(_fd);
	if (!curr_client->hasPassword()){

		serv.send_response(_fd, ":localhost 451 * :You have not registered\r\n");
		return;
	}
	if (args.size() < 2){
		serv.send_response(_fd, ":localhost 431 * :No nickname given\r\n");
	} 
	else if (serv.get_client_by_nickname(args[1]))
			serv.send_response(_fd, ":localhost 433 * " + args[1] + " :Nickname is already in use\r\n");
	else if (!isalpha(args[1][0]) ){

		serv.send_response(_fd, ":localhost 432 * " + args[1] + " :Erroneous nickname\r\n");
	}
	else
	{
		std::string old_nick = curr_client->getNickname();
		curr_client->setNickname(args[1]);
		if(!old_nick.empty()) {
		
			std::cout << "Client " << _fd << " has change name in " << args[1] << std::endl;
			std::string msg = ":" + old_nick + "!~" + curr_client->getUsername() + "@localhost NICK " + args[1] + "\r\n";
			for (std::map<std::string, Channel*>::iterator it = serv.getChannels().begin() ; it != serv.getChannels().end() ; it++) {

				if (it->second->isMember(_fd)){
					it->second->broadcast(msg, -1, serv);
				}
			}
		}
		else {

			std::string msg = ": * NICK " + args[1] + "\r\n";
			serv.send_response(_fd, msg);
		}
	}
}


void Command::handlePass(Server &serv, int _fd, std::vector<std::string> &args) {

	Client *curr_client = serv.get_client(_fd);

	if (args.size() < 2)
		serv.send_response(_fd, ":localhost 461 * PASS :Need more params\r\n");
	else if (curr_client->hasPassword() == true)
		serv.send_response(_fd, ":localhost 462 * :Already registered\r\n");
	else if(args[1] != serv.getPassword())
		serv.send_response(_fd, ":localhost 464 * :Password incorrect\r\n");
	else
	{
		curr_client->setHasPassword(true);
		// Note : "Success authentication" n'est pas une réponse standard IRC. 
		// Il est préférable d'attendre NICK et USER pour envoyer RPL_WELCOME.
	}
}

void Command::handleUser(Server &serv, int _fd, std::vector<std::string> &args) { 


	Client *curr_client = serv.get_client(_fd);

	if (!curr_client->hasPassword()) {

		serv.send_response(_fd, ":localhost 451 * :You have not registered\r\n");
		return;
	}
	
	std::string nick = "*";
	if (!curr_client->getNickname().empty())
		nick = curr_client->getNickname();

	if (args.size() < 5){

		serv.send_response(_fd, ":localhost 461 " + nick + " USER :Need more params\r\n");
		return;
	}
	else if (!curr_client->getUsername().empty()) {
		serv.send_response(_fd, ":localhost 462 " + nick + " :You may not register\r\n");
		return;
	}
	else{

		curr_client->setUsername(args[1]);
		std::string real = args[4];
		for (size_t i = 5 ; i < args.size(); i++) {

			real += " " + args[i];
		}
		if (!real.empty() && real[0] == ':')
			real.erase(0, 1);
		curr_client->setRealname(real);
		if(!curr_client->getNickname().empty() && curr_client->hasPassword() == true) {

			
			serv.send_response(_fd, ":localhost 001 " + curr_client->getNickname() + " :Welcome to the Internet Relay Network " + curr_client->getNickname() + "!~" + curr_client->getUsername() + "@localhost\r\n");
			curr_client->setRegistered(true);
		}
	}
}


void Command::handleJoin(Server &serv, int _fd, std::vector<std::string> &args) {

	Client *curr_client = serv.get_client(_fd);
	if (!ensureRegistered(serv, _fd, curr_client))
		return;

	if(args.size() < 2){

		serv.send_response(_fd, ":localhost 461 " + curr_client->getNickname() + " JOIN :Need more params\r\n");
		return;
	}
	std::string channel_name = args[1];
	if (!channel_name.empty() && channel_name[0] != '#')
		channel_name = "#" + channel_name;
	Channel *chan = serv.getChannel(channel_name);
	if (chan && chan->isMember(_fd))
	{
		serv.send_response(_fd, ":localhost 443 " + curr_client->getNickname() +  " " + channel_name + " :is already on channel\r\n");
		return;
	}
	if(!chan){

		chan = new Channel(channel_name);
		serv.add_channel(channel_name, chan);
		chan->addOperator(_fd);
	}
	if(chan->hasInviteOnly() == true && !chan->isInvited(curr_client->getNickname())) {

			serv.send_response(_fd, ":localhost 473 " + curr_client->getNickname() + " " + channel_name + " :Cannot join channel(+i)\r\n");
			return;
		
	}
	if(chan->getlimit() > 0 && chan->getMemberCount() >= chan->getlimit()) {

		serv.send_response(_fd, ":localhost 471 " + curr_client->getNickname() + " " + channel_name + " :Cannot join channel(+l)\r\n");
		return;

	}
	
	std::string provided_key = "";
	if (args.size() > 2)
		provided_key = args[2];
		
	if (chan->getKey() != "" && provided_key != chan->getKey()) {

		serv.send_response(_fd, ":localhost 475 " + curr_client->getNickname() + " " + channel_name + " :Cannot join channel(+k)\r\n");
		return;
	}
	chan->addMember(curr_client);
	std::string msg = ":" + curr_client->getNickname() + "!" + curr_client->getUsername() + "@localhost JOIN " + channel_name + "\r\n";
	chan->broadcast(msg, -1, serv);
	if (!chan->getTopic().empty()) {

		serv.send_response(_fd , ":localhost 332 " + curr_client->getNickname()  + " " + channel_name + " :" + chan->getTopic() + "\r\n");
	}
	std::string list = ":localhost 353 " + curr_client->getNickname() + " = " + channel_name + " :";
	list += chan->getMemberList();
	serv.send_response(_fd, list + "\r\n");

	serv.send_response(_fd, ":localhost 366 " + curr_client->getNickname() + " " + channel_name + " :End of /NAMES list\r\n");
}	


void Command::handlePart(Server &serv, int _fd, std::vector<std::string> &args) {

	Client *curr_client = serv.get_client(_fd);
	if (!ensureRegistered(serv, _fd, curr_client))
		return;

	if (args.size() < 2){

		serv.send_response(_fd, ":localhost 461 " + curr_client->getNickname() + " PART :Need more params\r\n");
		return;
	}
	std::string channel_name = args[1];
	std::string reason = buildReason(args, 2, "with no reason");
	Channel *chan = serv.getChannel(channel_name);

	if(chan == NULL){

		serv.send_response(_fd, ":localhost 403 " + curr_client->getNickname() + " " + channel_name + " :No such channel\r\n");
		return;
	}
	else{

		if (chan->isMember(_fd) == false){

			std::string msg = ":localhost 442 " + curr_client->getNickname() + " " + channel_name + " :You're not on that channel\r\n";
			serv.send_response(_fd, msg);
			return;
		}
		else{

			std::string msg = ":" + curr_client->getNickname() + "!" + curr_client->getUsername() + "@localhost PART " + channel_name + " :" + reason + "\r\n";
			chan->broadcast(msg, -1, serv);
			chan->removeMember(_fd);
			if(chan->getMemberCount() == 0)
				serv.deleteChannel(channel_name);
		}
	}
}



void Command::handleKick(Server &serv, int _fd, std::vector<std::string> &args) {

	Client *curr_client = serv.get_client(_fd);
	if (!ensureRegistered(serv, _fd, curr_client))
		return;


	if (args.size() < 3){

		serv.send_response(_fd, ":localhost 461 " + curr_client->getNickname() + " KICK :Need more params\r\n");
		return;
	}
	std::string channel_name = args[1];
	Channel *chan = serv.getChannel(channel_name);
	if (chan == NULL){

		std::string msg = ":localhost 403 " + curr_client->getNickname() + " " + channel_name +  " :No such channel\r\n";
		serv.send_response(_fd, msg);
		return;
	}
	if (chan->isOperator(_fd) == false) {

		std::string msg = ":localhost 482 " + curr_client->getNickname() + " " + channel_name + " :You're not channel operator\r\n";
		serv.send_response(_fd, msg);
		return;
	}
	Client *target = serv.get_client_by_nickname(args[2]);
	if (target == NULL || !chan->isMember(target->getFd())) {

		std::string msg = ":localhost 441 " + curr_client->getNickname() + " " + args[2] + " " + channel_name + " :They aren't on that channel\r\n";
		serv.send_response(_fd, msg);
		return;
	}
	
	std::string reason = "No reason";
	if (args.size() > 3)
		reason = buildReason(args, 3 , "No reason");
		
	std::string kick_msg = ":" + curr_client->getNickname() + "!" + curr_client->getUsername() + "@localhost KICK " + channel_name + " " + args[2] + " :" + reason + "\r\n";
	chan->broadcast(kick_msg, -1 , serv);
	chan->removeMember(target->getFd());
	if (chan->getMemberCount() == 0)
		serv.deleteChannel(channel_name);
}


void Command::handleTopic(Server &serv, int _fd, std::vector<std::string> &args) {

	Client *curr_client = serv.get_client(_fd);
	if (!ensureRegistered(serv, _fd, curr_client))
		return;


	if (args.size() < 2) {

		serv.send_response(_fd, ":localhost 461 " + curr_client->getNickname() + " TOPIC :Need more params\r\n");
		return;
	}
	std::string channel_name = args[1];
	Channel *chan = serv.getChannel(channel_name);
	if(chan == NULL) {

		std::string msg = ":localhost 403 " + curr_client->getNickname() + " " + channel_name +  " :No such channel\r\n";
		serv.send_response(_fd, msg);
		return;
	}
	if (chan->isMember(_fd) == false) {

		std::string msg = ":localhost 442 " + curr_client->getNickname() + " " + channel_name + " :You're not on that channel\r\n";
		serv.send_response(_fd, msg);
		return;
	}

	if (args.size() == 2) {

		if (chan->getTopic().empty()) {

			std::string msg = ":localhost 331 " + curr_client->getNickname() + " " + channel_name + " :No topic is set\r\n";
			serv.send_response(_fd, msg);
			return;

		}
		else {

			std::string msg = ":localhost 332 " + curr_client->getNickname() + " " + channel_name + " :" + chan->getTopic() + "\r\n";
			serv.send_response(_fd, msg);
			return;
		}
	}
	if (args.size() >= 3) {

		if(chan->hasTopicRestriction() == true) {

			if(chan->isOperator(_fd) == false) {

				serv.send_response(_fd, ":localhost 482 " + curr_client->getNickname() + " " + channel_name + " :You're not channel operator\r\n");
				return;
			}
		}
		std::string new_topic = args[2];
		for (size_t i = 3 ; i < args.size(); i++)
			new_topic += " " + args[i];

		if (new_topic[0] == ':')
			new_topic.erase(0, 1);
		chan->setTopic(new_topic);

		std::string msg = ":" + curr_client->getNickname() + "!" + curr_client->getUsername() + "@localhost TOPIC " + channel_name + " :" + new_topic + "\r\n";
		chan->broadcast(msg, -1 , serv);
	}
}


void Command::handleInvite(Server &serv, int _fd, std::vector<std::string> &args) {

	Client *me = serv.get_client(_fd);
	if (!ensureRegistered(serv, _fd, me))
		return;


	if (args.size() < 3) {

		serv.send_response(_fd, ":localhost 461 " + me->getNickname() + " INVITE :Need more params\r\n");
		return;
	}
	std::string channel_name = args[2];
	Channel *chan = serv.getChannel(channel_name);
	if (chan == NULL) {

		std::string msg = ":localhost 403 " + me->getNickname() + " " + channel_name +  " :No such channel\r\n";
		serv.send_response(_fd, msg);
		return;
	}
	if (chan->isMember(_fd) == false) {

		std::string msg = ":localhost 442 " + me->getNickname() + " " + channel_name + " :You're not on that channel\r\n";
		serv.send_response(_fd, msg);
		return;
	}
	if (chan->hasInviteOnly() && !chan->isOperator(_fd)) {

		serv.send_response(_fd , ":localhost 482 " + me->getNickname() + " " + channel_name + " :you're not channel operator\r\n");
		return;
	}
	Client *target = serv.get_client_by_nickname(args[1]);
	if (!target){

		std::string msg = ":localhost 401 " + me->getNickname() + " " + args[1] + " :No such nick/channel\r\n";
		serv.send_response(_fd, msg);
		return;
	}
	else {

		if (chan->isMember(target->getFd())){

			std::string msg = ":localhost 443 " + me->getNickname() + " " + args[1] + " " + args[2] + " :is already on channel\r\n";
			serv.send_response(_fd, msg);
			return;
		}
	}
	chan->addInvite(target->getNickname());
	std::string invit_msg = ":" + me->getNickname() + "!" + me->getNickname() +  "@localhost INVITE " + args[1] + " :" + channel_name + "\r\n";
	serv.send_response(target->getFd(), invit_msg);

	std::string confirm_msg = ":localhost 341 " + me->getNickname() + " " + args[1] + " " + channel_name + "\r\n";
	serv.send_response(_fd, confirm_msg);

}



void Command::handleMode(Server &serv, int _fd, std::vector<std::string> &args) {

	Client *me = serv.get_client(_fd);
	if (!ensureRegistered(serv, _fd, me))
		return;

	if (args.size() < 3) {

		serv.send_response(_fd, ":localhost 461 " + me->getNickname() + " MODE :Need more params\r\n");
		return;
	}
	std::string channel_name = args[1];
	std::string flag = args[2];

	Channel *chan = serv.getChannel(channel_name);
	if (chan == NULL) {

		std::string msg = ":localhost 403 " + me->getNickname() + " " + channel_name +  " :No such channel\r\n";
		serv.send_response(_fd, msg);
		return;
	}
	if (!chan->isOperator(_fd)){

		serv.send_response(_fd, ":localhost 482 " + me->getNickname() + " " + channel_name + " :You're not channel operator\r\n");
		return;
	}
	char modeSign = args[2][0];
	size_t index = 3;
	for (size_t i = 1; i < args[2].size() ; i++) {


		char c = flag[i];
		if ( c == 't') {

			chan->setTopicRestriction(modeSign == '+');
			std::string currentFlag;
			currentFlag += modeSign;
			currentFlag += c;
			std::string msg = ":" + me->getNickname() + "!" + me->getNickname() + "@localhost MODE " + channel_name + " " + currentFlag +"\r\n";
			chan->broadcast(msg ,-1 ,serv);
		}
		if (c == 'i') {


			chan->setInviteOnly(modeSign == '+');
			std::string currentFlag;
			currentFlag += modeSign;
			currentFlag += c;
			std::string msg = ":" + me->getNickname() + "!" + me->getNickname() + "@localhost MODE " + channel_name + " " + currentFlag +"\r\n";
			chan->broadcast(msg ,-1 ,serv);

		}
		if (c == 'l') {

			if (modeSign == '+') {

					if (index < args.size()) {

						std::string limit_str = args[index];
						index++;
						if (!isUnsignedNumber(limit_str)) {

							// Ce n'est pas une réponse standard exacte, mais on peut envoyer un format propre
							std::string msg =  ":localhost 472 " + me->getNickname() + " " + limit_str +  " : must be a digit\r\n";
							serv.send_response(_fd, msg);
							continue;
						}
						int limit_val = std::atoi(limit_str.c_str());
	
						if (limit_val >= 0 && limit_val < 10000) {

							chan->setLimit(limit_val);
							std::string msg = ":" + me->getNickname() + "!" + me->getNickname() + "@localhost MODE " + channel_name + " +l " + limit_str+ "\r\n";
							chan->broadcast(msg ,-1 ,serv);
						}
					}
			}
			else {

				chan->setLimit(0);
				std::string msg = ":" + me->getNickname() + "!" + me->getNickname() + "@localhost MODE " + channel_name + "-l\r\n";
				chan->broadcast(msg ,-1 ,serv);
			}
		}
		if (c == 'k') {

			if (modeSign == '+') {

				if (index < args.size()) {

					chan->setKey(args[index++]);
					std::string msg = ":" + me->getNickname() + "!" + me->getNickname() + "@localhost MODE " + channel_name + " +k " + chan->getKey() + "\r\n";
					chan->broadcast(msg ,-1 ,serv);
				}
			}
			else {

				chan->setKey("");
				std::string msg = ":" + me->getNickname() + "!" + me->getNickname() + "@localhost MODE " + channel_name + " -k\r\n";
				chan->broadcast(msg ,-1 ,serv);
				}
		}
		if (c == 'o') {
			
			if(modeSign == '+'){
				
				if (index < args.size()) {
					std::string target_nick = args[index];
					Client * target = serv.get_client_by_nickname(target_nick);
					if(target == NULL) {

						std::string msg = ":localhost 401 " + me->getNickname() + " " + target_nick + " :No such nick/channel\r\n";
						serv.send_response(_fd, msg);
						index++;
						continue;
					}
					else if(!chan->isMember(target->getFd())) {

						std::string msg = ":localhost 441 " + me->getNickname() + " " + target_nick + " " + channel_name + " :They aren't on that channel\r\n";
						serv.send_response(_fd, msg);
						index++;
						continue;
					}
					chan->addOperator(target->getFd());
					std::string msg = ":" + me->getNickname() + "!" + me->getNickname() + "@localhost MODE " + channel_name + " +o " + target->getNickname() + "\r\n";
					chan->broadcast(msg ,-1 ,serv);
					index++;

				}
		}
		else {

			if (index < args.size()) {
				std::string target_nick = args[index];
				Client * target = serv.get_client_by_nickname(target_nick);
				if(target == NULL) {

					std::string msg = ":localhost 401 " + me->getNickname() + " " + target_nick + " :No such nick/channel\r\n";
					serv.send_response(_fd, msg);
					index++;
					continue;
				}
				else if(!chan->isMember(target->getFd())) {

					std::string msg = ":localhost 441 " + me->getNickname() + " " + target_nick + " " + channel_name + " :They aren't on that channel\r\n";
					serv.send_response(_fd, msg);
					index++;
					continue;
				}
			chan->removeOperator(target->getFd());
			std::string msg = ":" + me->getNickname() + "!" + me->getNickname() + "@localhost MODE " + channel_name + " -o " + target->getNickname() + "\r\n";
			chan->broadcast(msg ,-1 ,serv);
			index++;

				}
			}
		}
	}
}



void Command::handleQuit(Server &serv, int _fd, std::vector<std::string> &args) {

	Client *user = serv.get_client(_fd);
	if (!user)
		return;
	std::string reason = buildReason(args, 1, "with no reason");
	serv.remove_client(_fd, reason);
}

void Command::handlePing(Server &serv, int _fd, std::vector<std::string> &args)
{
	Client *user = serv.get_client(_fd);
	if (args.size() < 2)
	{
		std::string nick = "*";
		if (user && !user->getNickname().empty())
			nick = user->getNickname();
		serv.send_response(_fd, ":localhost 409 " + nick + " :No origin specified\r\n");
		return;
	}

	std::string token = args[1];
	for (size_t i = 2; i < args.size(); i++)
		token += " " + args[i];
	if (!token.empty() && token[0] == ':')
		token.erase(0, 1);

	serv.send_response(_fd, ":localhost PONG localhost :" + token);
}



std::string Command::get_time() {

	time_t now = time(0);
	struct tm tstruct;
	char buf[80];

	tstruct = *localtime(&now);
	strftime(buf, sizeof(buf), "%H:%M:%S" , &tstruct);
	return std::string(buf);


}

void Command::handleBot(Server &serv, int _fd, std::vector<std::string> &args) {



	Client *user = serv.get_client(_fd);

	std::string msg = args[2];
	for (size_t i = 3; i < args.size(); i++)
		msg += " " + args[i];

	if (!msg.empty() && msg[0] == ':')
		msg.erase(0, 1);

	if (msg.find("!time") != std::string::npos)
		serv.send_response(_fd , ":Bobot!bot@localhost PRIVMSG " + user->getNickname() + " : it is actually " + get_time() + "\r\n");
	else if (msg.find("!joke") != std::string::npos) {

		int nb = rand() % 5;
		std::string joke;

		switch(nb) {

			case 0 : 
				joke = "Quelle différence y a-t-il entre Windows et un clou ? Aucune : tous deux sont destinés à se planter.";
				break;
			case 1 :
				joke = "Quand quelqu'un de triste joue aux jeux vidéo pour oublier, on peut dire qu'il se console.";
				break;
			case 2 :
				joke = "Pourquoi les geeks doivent-ils suivre une formation incendie ? A cause des pare-feux.";
				break;
			case 3 :
				joke = "Comment un informaticien répare sa voiture quand elle est en panne ? Il sort de la voiture, ferme toutes les fenêtres, retourne dans la voiture, et la redémarre.";
				break;
			case 4 :
				joke = "Un geek ne descend pas du métro. Il libère la RAM...";
				break;
		}

		std::string response = ":Bobot!bot@localhost PRIVMSG " + user->getNickname() + " :"  + joke + "\r\n";
		serv.send_response(_fd, response);
	}

}


void Command::handleBotchannel(Server &serv, int _fd, std::vector<std::string> &args) {


	(void) _fd;
	//Client *user = serv.get_client(_fd);
	Channel *chan = serv.getChannel(args[1]);

	std::string msg = "";
	if (args.size() > 2) {
		msg = args[2];
		for (size_t i = 3; i < args.size(); i++)
			msg += " " + args[i];
	}

	if (!msg.empty() && msg[0] == ':')
		msg.erase(0, 1);

	if (msg.find("!time") != std::string::npos) {

		std::string channel_msg = ":Bobot!bot@localhost PRIVMSG " + args[1] + " : it is actually " + get_time() + "\r\n";
		chan->broadcast(channel_msg , -1 , serv);
	}
	else if (msg.find("!joke") != std::string::npos) {

		int nb = rand() % 5;
		std::string joke;

		switch(nb) {

			case 0 : 
				joke = "Quelle différence y a-t-il entre Windows et un clou ? Aucune : tous deux sont destinés à se planter.";
				break;
			case 1 :
				joke = "Quand quelqu'un de triste joue aux jeux vidéo pour oublier, on peut dire qu'il se console.";
				break;
			case 2 :
				joke = "Pourquoi les geeks doivent-ils suivre une formation incendie ? A cause des pare-feux.";
				break;
			case 3 :
				joke = "Comment un informaticien répare sa voiture quand elle est en panne ? Il sort de la voiture, ferme toutes les fenêtres, retourne dans la voiture, et la redémarre.";
				break;
			case 4 :
				joke = "Un geek ne descend pas du métro. Il libère la RAM...";
				break;
		}

		std::string response = ":Bobot!bot@localhost PRIVMSG " + args[1] + " :"  + joke + "\r\n";
		chan->broadcast(response , -1 , serv);
	}
}