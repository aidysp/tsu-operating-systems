#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 8080
#define BUFFER_SIZE 1024

static volatile sig_atomic_t was_sighup = 0;
static volatile sig_atomic_t is_running = 1;

static void sighup_handler(int signal_number) {
    (void)signal_number;
    was_sighup = 1;
}

static void stop_handler(int signal_number) {
    (void)signal_number;
    is_running = 0;
}

int main(void) {
    int server_fd = -1;
    int client_fd = -1;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }

    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        perror("setsockopt");
        close(server_fd);
        return EXIT_FAILURE;
    }

    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("bind");
        close(server_fd);
        return EXIT_FAILURE;
    }

    if (listen(server_fd, 16) == -1) {
        perror("listen");
        close(server_fd);
        return EXIT_FAILURE;
    }

    struct sigaction action;
    memset(&action, 0, sizeof(action));
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;

    action.sa_handler = sighup_handler;
    if (sigaction(SIGHUP, &action, NULL) == -1) {
        perror("sigaction(SIGHUP)");
        close(server_fd);
        return EXIT_FAILURE;
    }

    action.sa_handler = stop_handler;
    if (sigaction(SIGINT, &action, NULL) == -1 || sigaction(SIGTERM, &action, NULL) == -1) {
        perror("sigaction(SIGINT/SIGTERM)");
        close(server_fd);
        return EXIT_FAILURE;
    }

    sigset_t blocked_mask;
    sigset_t original_mask;
    sigemptyset(&blocked_mask);
    sigaddset(&blocked_mask, SIGHUP);
    sigaddset(&blocked_mask, SIGINT);
    sigaddset(&blocked_mask, SIGTERM);

    if (sigprocmask(SIG_BLOCK, &blocked_mask, &original_mask) == -1) {
        perror("sigprocmask");
        close(server_fd);
        return EXIT_FAILURE;
    }

    printf("Сервер запущен (PID: %d) и слушает порт %d...\n", getpid(), PORT);

    while (is_running) {
        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(server_fd, &read_fds);
        int max_fd = server_fd;

        if (client_fd != -1) {
            FD_SET(client_fd, &read_fds);
            if (client_fd > max_fd) {
                max_fd = client_fd;
            }
        }

        int ready = pselect(max_fd + 1, &read_fds, NULL, NULL, NULL, &original_mask);

        if (ready == -1) {
            if (errno == EINTR) {
                if (was_sighup) {
                    printf("Получен сигнал SIGHUP!\n");
                    was_sighup = 0;
                }
                continue;
            }
            perror("pselect");
            break;
        }

        if (was_sighup) {
            printf("Получен сигнал SIGHUP!\n");
            was_sighup = 0;
        }

        if (FD_ISSET(server_fd, &read_fds)) {
            int new_fd = accept(server_fd, NULL, NULL);
            if (new_fd == -1) {
                perror("accept");
            } else {
                printf("Новое подключение (дескриптор %d).\n", new_fd);
                if (client_fd == -1) {
                    client_fd = new_fd;
                    printf("Соединение %d оставлено открытым для приёма данных.\n", client_fd);
                } else {
                    printf("Уже есть активное соединение (%d). Закрываем %d.\n", client_fd, new_fd);
                    close(new_fd);
                }
            }
        }

        if (client_fd != -1 && FD_ISSET(client_fd, &read_fds)) {
            char buffer[BUFFER_SIZE];
            ssize_t received = recv(client_fd, buffer, sizeof(buffer), 0);

            if (received > 0) {
                printf("Получено %zd байт от клиента.\n", received);
            } else if (received == 0) {
                printf("Клиент закрыл соединение.\n");
                close(client_fd);
                client_fd = -1;
            } else {
                perror("recv");
                close(client_fd);
                client_fd = -1;
            }
        }
    }

    printf("\nЗавершение работы сервера...\n");
    if (client_fd != -1) {
        close(client_fd);
    }
    if (server_fd != -1) {
        close(server_fd);
    }
    sigprocmask(SIG_SETMASK, &original_mask, NULL);

    return EXIT_SUCCESS;
}

