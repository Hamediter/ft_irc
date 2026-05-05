/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Channel.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mbenzira <mbenzira@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/11 12:05:09 by mbenzira          #+#    #+#             */
/*   Updated: 2026/04/14 11:44:01 by mbenzira         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CHANNEL_HPP
# define CHANNEL_HPP

#include <iostream>
#include <vector>
#include <string>
#include <map>
#include "Client.hpp"

class Server;

class Channel
{

	private:
		std::string _name;
		std::string _topic;
		std::map<int, Client*> _members;
		std::vector<int> _operators;
		std::vector<std::string> _invites;
		bool _topicOnly;
		bool _inviteOnly;
		size_t _limit;
		std::string _key;

	public:
		Channel(std::string name);
		~Channel();

		void addMember(Client *new_client);
		void removeMember(int _fd);
		bool isMember(int _fd);
		void broadcast(std::string message, int sender_fd, Server &serv);
		size_t getMemberCount() const;
		void addOperator(int _fd);
		void removeOperator(int _fd);
		bool isOperator(int _fd);
		std::string getTopic() const;
		void setTopic(std::string new_topic);
		void addInvite(std::string nick);
		bool isInvited(std::string nick);
		void setTopicRestriction(bool value);
		bool hasTopicRestriction() const ;
		void setInviteOnly(bool value);
		bool hasInviteOnly() const;
		void setLimit(size_t limit);
		size_t getlimit() const;
		void setKey(std::string key);
		std::string getKey() const;
		std::string getMemberList();


};

# endif