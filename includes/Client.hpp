/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mbenzira <mbenzira@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/25 13:19:09 by mbenzira          #+#    #+#             */
/*   Updated: 2026/04/14 15:42:47 by mbenzira         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once
#include <string>

class Client
{
private:
    int _fd;
    std::string _read_buffer;
    std::string _write_buffer;
    std::string _nickname;
    std::string _username;
    std::string _real_name;
    bool _is_registered;
    bool _has_password;

public:

    int getFd() const;
    void setFd(int fd);

    std::string &getReadBuffer();
    const std::string &getReadBuffer() const;

    std::string &getWriteBuffer();
    const std::string &getWriteBuffer() const;

    const std::string &getNickname() const;
    void setNickname(const std::string &nickname);

    const std::string &getUsername() const;
    void setUsername(const std::string &username);

    const std::string &getRealname() const;
    void setRealname(const std::string &realname);

    bool isRegistered() const;
    void setRegistered(bool registered);

    bool hasPassword() const;
    void setHasPassword(bool has_password);

    Client();
    ~Client();
};