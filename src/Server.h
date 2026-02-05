#ifndef SERVER_H // if server_h is not defined yet 
#define SERVER_H // define it

#include <sys/socket.h> // constants like "AF_INET" and "SOCK_STREAM"
#include <netinet/in.h> // for "struct sockaddr_in" 



struct Server {
  int domain;
  int service;
  int protocol;
  unsigned long interface;
  int port;
  int backlog;
  struct sockaddr_in address;
  int socket;

  void (*launch)(struct Server *server);

};

struct Server server_init(int domain, int service, int protocol, unsigned long interface, int port, int backlog);





#endif
