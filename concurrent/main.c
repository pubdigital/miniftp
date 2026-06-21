#include "arguments.h"
#include "server.h"
#include "utils.h"
#include "signals.h"
#include <stdio.h>
#include <stdlib.h>     // EXIT_*
#include <string.h>
#include <unistd.h>     // for close()
#include <arpa/inet.h>  // for inet_ntoa()
#include <errno.h>
#include <signal.h>
#include <syslog.h>

int main(int argc, char **argv) {
  struct arguments args;

  openlog("miniftp", LOG_PID | LOG_NDELAY, LOG_DAEMON);

  if (parse_arguments(argc, argv, &args) != 0) {
    closelog();
    return EXIT_FAILURE;
  }

  syslog(LOG_INFO, "Starting server on %s:%d", args.address, args.port);

  int listen_fd = server_init(args.address, args.port);
  if (listen_fd < 0) {
    closelog();
    return EXIT_FAILURE;
  }

  setup_signals();

  while(1) {
    struct sockaddr_in client_addr;

    memset(&client_addr, 0, sizeof(client_addr));
    int new_socket = server_accept(listen_fd, &client_addr);
    if (new_socket < 0) {
      continue;
    }

    pid_t pid = fork();
    if (pid < 0) {
      syslog(LOG_ERR, "fork failed: %m");
      close_fd(new_socket, "client (fork failed)");
      continue;
    }

    if (pid == 0) {
      // Child process

      // Join parent's PGID
      pid_t pgid = getpgrp();  // parent's PGID
      if (setpgid(0, pgid) < 0) {
        syslog(LOG_WARNING, "setpgid child failed: %m");
      }
      syslog(LOG_DEBUG, "Child PID %d PGID %d", getpid(), getpgrp());

      setup_child_signals();

      close(listen_fd); // Don't need the listener

      char client_ip[INET_ADDRSTRLEN];
      inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, sizeof(client_ip));
      syslog(LOG_INFO, "New connection from %s:%d handled by child PID %d", client_ip, ntohs(client_addr.sin_port), getpid());

      server_loop(new_socket); // Each child sets its own session

      syslog(LOG_INFO, "Child PID %d closing connection for %s:%d", getpid(), client_ip, ntohs(client_addr.sin_port));

      // https://en.cppreference.com/w/c/program/EXIT_status
      exit(EXIT_SUCCESS);
    } else {
      // Parent process
      close_fd(new_socket,"client socket");  // important to avoid socket leaks
    }
  }

  // NEVER GO HERE
  close_fd(listen_fd, "listening socket");
  closelog();

  // https://en.cppreference.com/w/c/program/EXIT_status
  return EXIT_SUCCESS;
}
