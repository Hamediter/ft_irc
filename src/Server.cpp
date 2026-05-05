/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Server.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mbenzira <mbenzira@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/25 13:17:14 by mbenzira          #+#    #+#             */
/*   Updated: 2026/04/20 18:38:46 by mbenzira         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../includes/Server.hpp"

#include "../includes/Command.hpp"

bool Server::signal_received = false;

Server::Server(int _port, std::string _password) : _port(_port), _password(_password), _socket_server(-1)
{
}

Server::~Server()
{
    stop();
    for(std::map<std::string, Channel*>::iterator it = _channels.begin(); it != _channels.end(); it++)
        delete it->second;

    _channels.clear();
}

void Server::new_socket()
{
    if (_socket_server >= 0)
    {
        close(_socket_server);
        _socket_server = -1;
    }
    _socket_server = socket(AF_INET, SOCK_STREAM, 0);
    if(_socket_server == -1)
        throw std::runtime_error("Error, socket creation failed");
    int reuse = 1;
    if(setsockopt(_socket_server, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) == -1)
        throw std::runtime_error("Error, setsockopt failed");
    struct sockaddr_in address = {};
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(_port);
    if(bind(_socket_server, (struct sockaddr*)&address, sizeof(address)) == -1)
        throw std::runtime_error("Error, bind failed");
    if(listen(_socket_server, SOMAXCONN) == -1)
        throw std::runtime_error("Error, listen failed");
    fcntl(_socket_server, F_SETFL, O_NONBLOCK);
    _pollfd.clear();
    pollfd pfd = {};
    pfd.fd = _socket_server;
    pfd.events = POLLIN;
    pfd.revents = 0;
    _pollfd.push_back(pfd);
}

void Server::new_client()
{
    struct sockaddr_in clientaddr;
    memset(&clientaddr, 0, sizeof(clientaddr));
    socklen_t clientLen = sizeof(clientaddr);
    int client_fd = accept(_socket_server, (struct sockaddr*)&clientaddr, &clientLen);
    if (client_fd < 0)
        return ;
    fcntl(client_fd, F_SETFL, O_NONBLOCK);
    struct pollfd client_socket;
    client_socket.fd = client_fd;
    client_socket.events = POLLIN;
    client_socket.revents = 0;
    _pollfd.push_back(client_socket);
    Client new_c;
    new_c.setFd(client_fd);
    _client[client_fd] = new_c;
    std::cout << "New client connected with FD: " << client_fd << std::endl;
}

bool Server::read_client(int _fd)
{
    std::map<int, Client>::iterator client_it = _client.find(_fd);
    if (client_it == _client.end())
        return false;

    char buffer[513];
    memset(buffer, 0, sizeof(buffer));
    ssize_t bytes_read = recv(_fd, buffer, sizeof(buffer) - 1, 0);    
    
    if (bytes_read <= 0)
    {
        std::cout << "Client FD " << _fd << " disconnected." << std::endl;
        remove_client(_fd, "Connection closed");
        return false;
    }
    client_it->second.getReadBuffer().append(buffer, bytes_read);
    
    size_t pos;
    while ((pos = client_it->second.getReadBuffer().find("\r\n")) != std::string::npos)
    {
        std::string command = client_it->second.getReadBuffer().substr(0, pos);
        client_it->second.getReadBuffer().erase(0, pos + 2);
       Command::execute(*this, _fd, command);

        client_it = _client.find(_fd);
        if (client_it == _client.end())
            return false;
    }
    return true;
}

void Server::run()
{
    new_socket();
    std::cout << "Server listening on port " << _port << std::endl;
    while (Server::signal_received == false)
    {
        for (size_t i = 0; i < _pollfd.size(); i++)
        {
            if (_pollfd[i].fd != _socket_server)
            {
                if (!_client[_pollfd[i].fd].getWriteBuffer().empty())
                    _pollfd[i].events = POLLIN | POLLOUT;
                else
                    _pollfd[i].events = POLLIN;
            }
        }
        int poll_count = poll(&_pollfd[0], _pollfd.size(), -1); 
        if (poll_count < 0 && Server::signal_received == false)
            throw std::runtime_error("Error, poll failed");
            
        for (size_t i = 0; i < _pollfd.size();)
        {
            if (_pollfd[i].revents & (POLLERR | POLLHUP | POLLNVAL))
            {
                std::cout << "Client FD " << _pollfd[i].fd << " disconnected (Error/Hup)." << std::endl;
                remove_client(_pollfd[i].fd, "Connection error");
                continue;
            }
            if (_pollfd[i].revents & POLLOUT)
            {
                std::string &msg = _client[_pollfd[i].fd].getWriteBuffer();
                ssize_t bytes_sent = send(_pollfd[i].fd, msg.c_str(), msg.length(), 0);
                
                if (bytes_sent > 0)
                    msg.erase(0, bytes_sent);
            }
            if (_pollfd[i].revents & POLLIN)
            {
                if (_pollfd[i].fd == _socket_server)
                {
                    new_client();
                    i++;
                }
                else
                {
                    if (read_client(_pollfd[i].fd) == false)
                        continue;
                    else
                        i++;
                }
            }
            else
                i++;
        }
    }
}

void Server::stop()
{
    for (size_t i = 0; i < _pollfd.size(); i++)
    {
        if (_pollfd[i].fd >= 0)
            close(_pollfd[i].fd);
    }
    _pollfd.clear();
    _client.clear();
    _socket_server = -1;
}


Client* Server::get_client(int fd)
{
    if (_client.find(fd) != _client.end())
        return &_client[fd];
    return NULL;
}

Client* Server::get_client_by_nickname(std::string _nickname)
{
    for (std::map<int, Client>::iterator it = _client.begin(); it != _client.end(); ++it)
    {
        if (it->second.getNickname() == _nickname)
            return &(it->second);
    }
    return NULL;
}

void Server::release_nickname(int _fd)
{
    std::map<int, Client>::iterator it = _client.find(_fd);

    if (it == _client.end())
        return;
    if (!it->second.getNickname().empty())
        it->second.setNickname("");
}

void Server::remove_client(int _fd, const std::string &_reason)
{
    if (_fd == _socket_server)
        return;

    std::map<int, Client>::iterator client_it = _client.find(_fd);
    if (client_it == _client.end())
        return;

    std::string nick = client_it->second.getNickname();
    std::string user = client_it->second.getUsername();
    std::string quit_msg;
    if (!nick.empty())
        quit_msg = ":" + nick + "!" + user + "@localhost QUIT :" + _reason + "\r\n";

    for (std::map<std::string, Channel*>::iterator chan_it = _channels.begin(); chan_it != _channels.end();)
    {
        Channel *chan = chan_it->second;

        if (chan->isMember(_fd))
        {
            chan->removeMember(_fd);
            if (!quit_msg.empty())
                chan->broadcast(quit_msg, -1, *this);
        }
        if (chan->getMemberCount() == 0)
        {
            delete chan;
            _channels.erase(chan_it++);
            continue;
        }
        ++chan_it;
    }

    release_nickname(_fd);
    close(_fd);
    _client.erase(_fd);

    for (size_t i = 0; i < _pollfd.size(); i++)
    {
        if (_pollfd[i].fd == _fd)
        {
            _pollfd.erase(_pollfd.begin() + i);
            break;
        }
    }
}

void Server::send_response(int _fd, std::string _message)
{
    if (_client.find(_fd) == _client.end())
        return;

    while (!_message.empty() && (_message[_message.size() - 1] == '\r' || _message[_message.size() - 1] == '\n'))
        _message.erase(_message.size() - 1);
    _client[_fd].getWriteBuffer() += _message + "\r\n";
}

std::string Server::getPassword() const {

    return (_password);
}


void    Server::add_channel(std::string _name, Channel* _chan) 
{

    _channels[_name] = _chan;
}



Channel*   Server::getChannel(std::string _name)
{

    if (_channels.find(_name) != _channels.end())
        return _channels[_name];
    return NULL;
}


 void Server::deleteChannel(std::string _name)
 {

     std::map<std::string, Channel*>::iterator it = _channels.find(_name);

    if (it != _channels.end()){

        delete it->second;
        _channels.erase(it);
    }
 }


 std::map<std::string, Channel*> &Server::getChannels() 
{
    return _channels;
}
