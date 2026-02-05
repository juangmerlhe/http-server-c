#include "Server.h"

#include <stdio.h>
#include <unistd.h>
#include <string.h> // for strlen and strrchr
#include <stdlib.h>
#include <sys/wait.h> // controls process states (waitpid() etc...)
#include <signal.h> // definitions for signals (everything related to sigaction())
#include <errno.h>
#include <sys/sendfile.h> // the sendfile() system call
#include <fcntl.h>        // for open() (needed for sendfile)
#include <sys/stat.h>     // for fstat() (to get file size cleanly)


void handle_sigchld(int sig) {
  int saved_errno = errno; // save value of errno to not alter it 

  // -1: wait for any child ; NULL: i dont care about the exit code (how they died) 
  // WNOHANG: dont block if there are no zombie processes left
  // thi loops until waitpid returns 0 (no more "zombies")
  // otherwise, if more than 1 child died at the exact same time, the os sends only 1 signal
  while (waitpid(-1, NULL, WNOHANG) > 0);
  errno = saved_errno; // put the value back 
}

void send_404(int fd) {
  char *body = "<html><body><h1>404: File Not Found</h1></body></html>";
  size_t body_len = strlen(body);
  // make the header
  char header[1024];
  sprintf(header, "HTTP/1.1 404 Not Found\r\nContent-Type: text/html\r\nContent-Length: %ld\r\n\r\n", body_len);

  // send it
  write(fd, header, strlen(header));
  write(fd, body, body_len);
}


int send_file(int new_fd, char *filename, char *content_type) {
  // unlike fopen, open returns an fd ; filename: path to the file
  // O_RDONLY: read only flag
  int fd = open(filename, O_RDONLY); 

  if (fd == -1) {
    send_404(new_fd);
    return 1;
  }

  struct stat file_stat;
  // fill the struct with the info from the fd
  fstat(fd, &file_stat);
  off_t fsize = file_stat.st_size; // off_t: long int but for file sizes

  char header[1024];
  sprintf(header, "HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %ld\r\n\r\n", content_type, fsize);
  write(new_fd, header, strlen(header));

  // new_fd: destination socket ; fd: source socket
  // NULL: offset, start reading from the beginning ; fsize: ammount of bytes
  sendfile(new_fd, fd, NULL, fsize);

  close(fd);
}

char *get_mime_type(char *filename) {
  char *dot = strrchr(filename, '.'); // reads from right to left until it finds a '.'

  // if no dot found assume plain text
  if (!dot) {
    return "text/plain";
  }

  // point to the character after the dot
  char *extension = dot + 1;

  if (strcmp(extension, "html") == 0) {
    return "text/html";
  }
  else if (strcmp(extension, "png") == 0) {
    return "image/png";
  }
  else if (strcmp(extension, "css") == 0) {
    return "text/css";
  }
  else if (strcmp(extension, "js") == 0) {
    return "application/javascript";
  }

  // default for unknown extensions
  return "text/plain";
}

int main() {

  struct Server server = server_init(AF_INET, SOCK_STREAM, 0, INADDR_ANY, 8080, 10);

  // SIGNAL SETUP
  // this tells how to behave when a signal hits to the kernel
  struct sigaction sa;

  // when the signal hits, jump to this address (the function)
  sa.sa_handler = &handle_sigchld;

  // empties the list of the signals to block, we just want to block SIGCHLD (automatic)
  sigemptyset(&sa.sa_mask);

  // if accept() is interrupted by this signal,
  // the kernel will automatically restart the function (accept) from the beginning
  // without this, accept() would wake up and fail with error EINTR.
  sa.sa_flags = SA_RESTART;

  // SIGCHLD: these rules only apply for the case where a process dies 
  // &sa: pointer to the new rules -> kernel updates its internal table for the process
  // NULL: if i passed a pointer, the kernel would fill it with the previous "rules"
  if (sigaction(SIGCHLD, &sa, NULL) == -1) {
    perror("sigaction");
    exit(1);
  }


  printf("Starting server...\n");

  while(1) {

    // wait for a client
    int new_fd = accept(server.socket, NULL, NULL);
    if (new_fd < 0) {
      perror("Accept failed\n");
      continue; // don't kill the server, go back to accept() to wait for next client
    }  
    int pid = fork();

    if (pid == 0) { 
      // CHILD PROCESS

      close(server.socket); // child doesnt need that socket

      // make a buffer 
      char buffer[30000] = {0};

      // read the message: read() puts the bytes from the socket in the buffer
      int read_return_value = read(new_fd, buffer, 30000);

      // print the message to the terminal
      printf("_____REQUEST RECEIVED_____\n");
      printf("%s\n", buffer);
      printf("__________________________\n");

      char uri[255];
      int j = 0;
      for (int i = 0; i < read_return_value ; ++i) {
        if (buffer[i] == ' ') {
          i++;
          while (buffer[i] != ' ' && i < read_return_value) {
            uri[j] = buffer[i];
            j++;
            i++;
          }
          uri[j] = '\0';
          break;
        }
      }
      // security check
      // if the user tries to go up in the dorectory using "/../" -> he gets blocked
      if (strstr(uri, "..")) {
        send_404(new_fd);
        close(new_fd);
        exit(0);
      }



      char *filename = uri + 1;


      if (strlen(filename) == 0) { filename = "index.html";}

      char *type = get_mime_type(filename);

      send_file(new_fd, filename, type);

      close(new_fd);

      exit(0);

    }
    else {
      // PARENT PROCESS
      close(new_fd); // close the client (handled by child process)
    }
  }







}
