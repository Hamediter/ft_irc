/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Channel.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mbenzira <mbenzira@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/25 11:26:16 by mbenzira          #+#    #+#             */
/*   Updated: 2026/04/14 11:44:01 by mbenzira         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Channel.hpp"
#include "Client.hpp"
#include "Server.hpp"


Channel::Channel(std::string name) : _name(name)
{
	_topicOnly = false;
	_inviteOnly = false;
	_limit = 0;
	_key = "";
}


Channel::~Channel()
{

}



void Channel::addMember(Client *new_client) {


	if (this->_members.empty()) {

		_operators.push_back(new_client->getFd());
	}
	_members[new_client->getFd()] = new_client;

	std::cout << new_client->getNickname() << " has join the channel" << std::endl;
}



void Channel::removeMember(int _fd) {

	_members.erase(_fd);

	removeOperator(_fd);

}


void Channel::broadcast(std::string message, int sender_fd, Server &serv) {


	for(std::map<int, Client*>::iterator it = _members.begin() ; it != _members.end(); it++) {

		if(it->first != sender_fd){

			serv.send_response(it->first, message);
		}
	}
}


bool Channel::isMember(int _fd) {

	if (_members.find(_fd) != _members.end())
		return true;
	else
		return false;

}

size_t Channel::getMemberCount() const {

	return _members.size();

}


bool Channel::isOperator(int _fd) {

	for(std::vector<int>::iterator it = _operators.begin() ; it != _operators.end(); it++) {

		if (*it == _fd)
			return true;	
	}
	return false;
}



void Channel::addOperator(int _fd) {

	if (!isOperator(_fd))
		_operators.push_back(_fd);


}



void Channel::removeOperator(int _fd) {

for(std::vector<int>::iterator it = _operators.begin() ; it != _operators.end(); it++) {

		if (*it == _fd){
			_operators.erase(it);
			break;
		}
	}


}
	

std::string Channel::getTopic() const {

	return _topic;
}



void Channel::setTopic(std::string new_topic) {

	_topic = new_topic;

}

void Channel::addInvite(std::string nick) {

	for(std::vector<std::string>::iterator it = _invites.begin() ; it != _invites.end() ; it++){
		if (*it == nick)
			return;
	}
	_invites.push_back(nick); 

}

bool Channel::isInvited(std::string nick) {

	for(std::vector<std::string>::iterator it = _invites.begin() ; it != _invites.end() ; it++){
		if (*it == nick)
			return true;
	}
	return false;
}


void Channel::setTopicRestriction(bool value) {

	_topicOnly = value;
}



bool Channel::hasTopicRestriction() const {

	return _topicOnly;
}

void Channel::setInviteOnly(bool value) {

	_inviteOnly = value;

}

bool Channel::hasInviteOnly() const {


	return _inviteOnly;

}


void Channel::setLimit(size_t limit){

	_limit = limit;

}



size_t Channel::getlimit() const {

	return _limit;
}

void Channel::setKey(std::string key) {

	_key = key;


}

std::string Channel::getKey() const {

	return _key;
}


std::string Channel::getMemberList() {

	std::string list = "";
	for(std::map<int, Client*>::iterator it = _members.begin() ; it != _members.end(); it++) {

		if (!list.empty()) 
			list += " ";

		if (this->isOperator(it->first))
			list += "@";

		list += it->second->getNickname();
	}

	return list;

}