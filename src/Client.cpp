/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mbenzira <mbenzira@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/25 13:19:38 by mbenzira          #+#    #+#             */
/*   Updated: 2026/04/14 15:42:47 by mbenzira         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../includes/Client.hpp"

Client::Client()
{
    _fd = -1;
    _read_buffer = "";
    _write_buffer = "";
    _nickname = "";
    _username = "";
    _real_name = "";
    _is_registered = false;
    _has_password = false;
}


Client::~Client()
{
}


int Client::getFd() const {

    return _fd;
}

void Client::setFd(int fd)
{
    _fd = fd;
}

std::string &Client::getReadBuffer()
{
    return _read_buffer;
}

const std::string &Client::getReadBuffer() const
{
    return _read_buffer;
}

std::string &Client::getWriteBuffer()
{
    return _write_buffer;
}

const std::string &Client::getWriteBuffer() const
{
    return _write_buffer;
}


const std::string &Client::getNickname() const
{
    return _nickname;
}

void Client::setNickname(const std::string &nickname)
{
    _nickname = nickname;
}

 const std::string &Client::getUsername() const {

    return _username;
 }

 void Client::setUsername(const std::string &username)
 {
    _username = username;
 }



 const std::string &Client::getRealname() const {

    return _real_name;
 }

 void Client::setRealname(const std::string &realname)
 {
    _real_name = realname;
 }

 bool Client::isRegistered() const
 {
    return _is_registered;
 }

 void Client::setRegistered(bool registered)
 {
    _is_registered = registered;
 }

 bool Client::hasPassword() const
 {
    return _has_password;
 }

 void Client::setHasPassword(bool has_password)
 {
    _has_password = has_password;
 }