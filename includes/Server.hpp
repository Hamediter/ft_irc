/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Server.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mbenzira <mbenzira@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/25 13:16:55 by mbenzira          #+#    #+#             */
/*   Updated: 2026/04/20 18:38:37 by mbenzira         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include "Client.hpp"
#include <sys/socket.h>
#include <poll.h>
#include <string>
#include <stdexcept>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <map>
#include <vector>
#include <iostream>
#include <cstring> 
#include "Channel.hpp"

class Server {
    private:
        std::map<int, Client> _client;
        std::map<std::string, Channel*> _channels;
        std::vector<struct pollfd> _pollfd;
        int _port;
        std::string _password;
        int _socket_server;

    public:
        Server(int _port, std::string _password);
        ~Server();
        
        static bool signal_received;
        
        void run();
        void stop();
        void new_socket();
        void new_client();
        bool read_client(int _fd);
        
        Client*         get_client(int _fd);
        Client*         get_client_by_nickname(std::string _nickname);
        void            release_nickname(int _fd);
        void            remove_client(int _fd, const std::string &_reason);
        void            send_response(int _fd, std::string _message);
        std::string     getPassword() const;
        void            add_channel(std::string _name, Channel* _chan);
        Channel*        getChannel(std::string _name);
        void deleteChannel(std::string _name);
        std::map<std::string, Channel*> &getChannels();
        void initBot();
};