// signal.c

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>   // for pid_t
#include <syslog.h>

#include "signals.h"
#include "session.h"    // for current_sess
#include "utils.h"      // for close_fd()

int server_socket = -1;

static void handle_sigint(int sig) {
  (void)sig;
  static volatile sig_atomic_t in_handler = 0;


  if (in_handler) {
    syslog(LOG_CRIT, "SIGINT handler reentered!");
    return; // Avoid running handler twice concurrently
  }
  in_handler = 1;

  static int sigint_count = 0;
  syslog(LOG_NOTICE, "SIGINT handler called (count = %d) in PID %d", ++sigint_count, getpid());

  syslog(LOG_NOTICE, "SIGINT received. Shutting down...");

  // Close listening socket
  if (server_socket >= 0) {
    close_fd(server_socket,"listen socket");
    server_socket = -1;
  }

  // Block SIGINT while performing shutdown
  sigset_t blockset, oldset;
  sigemptyset(&blockset);
  sigaddset(&blockset, SIGINT);
  if (sigprocmask(SIG_BLOCK, &blockset, &oldset) < 0) {
    syslog(LOG_ERR, "sigprocmask error: %m");
  }

  // Kill entire process group
  pid_t pgid = getpgrp(); // or getpgid(0)
  if (killpg(pgid, SIGTERM) < 0) {
    syslog(LOG_ERR, "killpg error: %m");
  }

  // Reap any children
  while (waitpid(-1, NULL, WNOHANG) > 0);

  // Restore previous signal mask (optional here since we're exiting)
  sigprocmask(SIG_SETMASK, &oldset, NULL);


  exit(EXIT_SUCCESS);
}

// --- SIGTERM handler for parent ---
static void handle_sigterm(int sig) {
  (void)sig;

  static volatile sig_atomic_t in_handler = 0;
  if (in_handler) {
    syslog(LOG_CRIT, "SIGTERM handler reentered in parent!");
    return;
  }
  in_handler = 1;

  syslog(LOG_NOTICE, "SIGTERM received in parent. Shutting down (PID %d)...", getpid());

  // Close listening socket if open
  if (server_socket >= 0) {
    close_fd(server_socket, "listen socket");
    server_socket = -1;
  }

  // Kill all children in process group
  pid_t pgid = getpgrp();
  syslog(LOG_DEBUG, "Sending SIGTERM to process group %d", (int)pgid);
  if (killpg(pgid, SIGTERM) < 0) {
    syslog(LOG_ERR, "killpg (parent) failed: %m");
  }

  // Reap children
  while (waitpid(-1, NULL, WNOHANG) > 0);

  exit(EXIT_SUCCESS);
}

// --- SIGTERM handler for children ---
static void handle_sigterm_child(int sig) {
  (void)sig;

  syslog(LOG_NOTICE, "Child PID %d received SIGTERM, cleaning up...", getpid());

  if (current_sess) {
    if (current_sess->control_sock >= 0) {
      close_fd(current_sess->control_sock, "control socket");
      current_sess->control_sock = -1;
    }
    if (current_sess->data_sock >= 0) {
      close_fd(current_sess->data_sock, "data socket");
      current_sess->data_sock = -1;
    }
  }

  exit(EXIT_SUCCESS);
}

void setup_signals(void) {
  struct sigaction sa;

    // Set parent as group leader
  if (setpgid(0, 0) < 0) {
    syslog(LOG_CRIT, "setpgid parent failed: %m");
    exit(EXIT_FAILURE);
  }

  syslog(LOG_DEBUG, "Setting up signal handlers for parent in PID %d with PGID %d", getpid(), getpgrp());

  // Setup SIGINT and SIGTERM for parent

  sigemptyset(&sa.sa_mask);
  sigaddset(&sa.sa_mask, SIGINT);  // Block SIGINT while handler runs

  sa.sa_flags = SA_RESTART;        // Restart interrupted syscalls

  sa.sa_handler = handle_sigint;

  // Handle SIGINT
  if (sigaction(SIGINT, &sa, NULL) == -1) {
    syslog(LOG_CRIT, "sigaction SIGINT failed: %m");
    exit(EXIT_FAILURE);
  }
  syslog(LOG_DEBUG, "SIGINT handler installed in PID %d", getpid());

  // Handle SIGTERM, same mask and flags, but different handler
  sa.sa_handler = handle_sigterm;

  if (sigaction(SIGTERM, &sa, NULL) == -1) {
    syslog(LOG_CRIT, "sigaction SIGTERM failed: %m");
    exit(EXIT_FAILURE);
  }

  // Ignore SIGCHLD to avoid zombie children
  sa.sa_handler = SIG_IGN;
  sigemptyset(&sa.sa_mask); // Clear mask for SIG_IGN
  sa.sa_flags = 0;

  if (sigaction(SIGCHLD, &sa, NULL) == -1) {
    syslog(LOG_CRIT, "sigaction SIGCHLD failed: %m");
    exit(EXIT_FAILURE);
  }
}

void setup_child_signals(void) {
  struct sigaction sa;

  syslog(LOG_DEBUG, "Setting up signal handlers for child in PID %d", getpid());

  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  sa.sa_handler = handle_sigterm_child;

  if (sigaction(SIGTERM, &sa, NULL) == -1) {
    syslog(LOG_CRIT, "sigaction SIGTERM (child) failed: %m");
    exit(EXIT_FAILURE);
  }
  syslog(LOG_DEBUG, "SIGTERM handler for child installed in PID %d", getpid());

  // Ignore SIGINT in child so SIGTERM handler can work properly
  sa.sa_handler = SIG_IGN;
  if (sigaction(SIGINT, &sa, NULL) == -1) {
    syslog(LOG_CRIT, "sigaction SIGINT (child) failed: %m");
    exit(EXIT_FAILURE);
  }

  // restore default for SIGCHLD
  sa.sa_handler = SIG_DFL;
  sigaction(SIGCHLD, &sa, NULL);
}

// --- Restore all defaults (used by children before exec or clean exit)
void reset_signals(void) {
  struct sigaction sa;

  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  sa.sa_handler = SIG_DFL;

  sigaction(SIGINT, &sa, NULL);
  sigaction(SIGTERM, &sa, NULL);
  sigaction(SIGCHLD, &sa, NULL);
}
