#include "Server.h"

#include <stdio.h>
#include <stdlib.h> // for error handling



struct Server server_init(int domain, int service, int protocol, unsigned long interface, int port, int backlog) {
  
  struct Server server;

  server.domain = domain;       // ipv4 or ipv6, AF_INET for ipv4
  server.service = service;     // tcp or udp, SOCK_STREAM for tcp
  server.protocol = protocol;   // 0 to pick the default protocol
  server.interface = interface; // where to accept connections from, INADDR_ANY to accept from everywhere
  server.port = port;
  server.backlog = backlog;     // max length of the clients queue

  // construct the server's address
  server.address.sin_family = domain;
  // convert the port and IP from the computer's internal ordering (Host Byte Order) to the internet's standard ordering (Network Byte Order)
  server.address.sin_port = htons(port);
  server.address.sin_addr.s_addr = htonl(interface);

  // create a socket for the server
  server.socket = socket(domain, service, protocol);
  if (server.socket < 0) {
    perror("Socket creation failed");
    exit(1);
  }

  // option is SO_REUSEADDR -> we want to reuse the address after killing the server
  int opt = 1;
  if(setsockopt(server.socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) { // option is SO_REUSEADDR -> we want to reuse the address after killing the server
    perror("Setsockopt failed");
    exit(1);
  }

  // combine the socket with the address
  if (bind(server.socket, (struct sockaddr*)&server.address, sizeof(server.address)) < 0) {
    perror("Bind failed");
    exit(1);
  }
  
  // making the socket passive 
  if (listen(server.socket, server.backlog) < 0) {
    perror("Listen failed");
    exit(1);
  }
  
  return server;
}




