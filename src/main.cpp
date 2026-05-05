#include <cstdlib>
#include <iostream>
#include "../includes/Server.hpp"
#include <cerrno>
#include <climits>
#include <stdexcept>
#include <csignal>


void signal_handler(int signum)
{
    (void)signum;
    std::cout << "\nSignal received, shutting down server..." << std::endl;
    Server::signal_received = true;
}

static int valid_arg(char* port, char *pass)
{
  char* end;
  long  nb;

  if (!port || !pass)
    throw (std::runtime_error("missing arguments"));
  if (!pass[0])
    throw (std::runtime_error("empty password"));
  if (!port[0])
    throw (std::runtime_error("empty port"));

  errno = 0;
  nb = std::strtol(port, &end, 10);
  if (errno == ERANGE || nb < INT_MIN || nb > INT_MAX)
    throw (std::runtime_error("port number overflow"));
  if (end == port || *end != '\0')
    throw (std::runtime_error("invalid port format"));
  if (nb <= 0 || nb > 65535)
    throw (std::runtime_error("invalid port"));
  if (nb <= 1024)
    throw (std::runtime_error("port reserved for system applications"));
  return (static_cast<int>(nb));
}

int main(int ac, char **av)
{
    if (ac != 3)
    {
        std::cout << "./ircserv <port> <password>"<< std::endl;
        return(1);
    }
    signal(SIGINT, signal_handler);
    signal(SIGQUIT, signal_handler);
    signal(SIGTERM, signal_handler);
    signal(SIGPIPE, SIG_IGN);
    
    try
    {
        int port = valid_arg(av[1], av[2]);
        Server server(port, av[2]);
        server.run();
    }
    catch(const std::exception& e)
    {
        std::cerr << "Server Error: " << e.what() << '\n';
    }
    std::cout << "The server shutdown was successful." << std::endl;
    return 0;
}
