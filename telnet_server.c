#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <sys/select.h>

#define MAX_CLIENTS 64

typedef struct {
    int fd;
    int is_auth; 
} TelnetClient;


int check_login(char *credentials) {
    FILE *f = fopen("database.txt", "r");
    if (!f) return 0; 

    char line[256];
    int matched = 0;
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0; 
        if (strcmp(line, credentials) == 0) {
            matched = 1;
            break;
        }
    }
    fclose(f);
    return matched;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Sai cu phap! Su dung: %s <port>\n", argv[0]);
        return 1;
    }

    int port = atoi(argv[1]);
    int listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == -1) return 1;

    int opt = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    bind(listener, (struct sockaddr *)&addr, sizeof(addr));
    listen(listener, 5);

    printf("Telnet Server dang lang nghe o cong %d...\n", port);

    TelnetClient clients[MAX_CLIENTS] = {0};
    fd_set master_set, read_set;
    FD_ZERO(&master_set);
    FD_SET(listener, &master_set);
    int max_fd = listener;

    char buf[1024];

    while (1) {
        read_set = master_set;
        if (select(max_fd + 1, &read_set, NULL, NULL, NULL) < 0) break;

        for (int i = 0; i <= max_fd; i++) {
            if (FD_ISSET(i, &read_set)) {
                if (i == listener) {
                    int new_client = accept(listener, NULL, NULL);
                    if (new_client != -1) {
                        FD_SET(new_client, &master_set);
                        if (new_client > max_fd) max_fd = new_client;

                        for (int j = 0; j < MAX_CLIENTS; j++) {
                            if (clients[j].fd == 0) {
                                clients[j].fd = new_client;
                                clients[j].is_auth = 0;
                                break;
                            }
                        }
                        char *prompt = "Vui long nhap tai khoan (user pass): ";
                        send(new_client, prompt, strlen(prompt), 0);
                    }
                } 

                else {
                    int n_recv = recv(i, buf, sizeof(buf) - 1, 0);
                    
                    if (n_recv <= 0) {
                        close(i);
                        FD_CLR(i, &master_set);
                        for (int j = 0; j < MAX_CLIENTS; j++) {
                            if (clients[j].fd == i) { clients[j].fd = 0; break; }
                        }
                    } else {
                        buf[n_recv] = '\0';
                        buf[strcspn(buf, "\r\n")] = 0;

                        int c_idx = -1;
                        for (int j = 0; j < MAX_CLIENTS; j++) {
                            if (clients[j].fd == i) { c_idx = j; break; }
                        }

                        if (c_idx != -1) {
                            if (clients[c_idx].is_auth == 0) {
                                if (check_login(buf)) {
                                    clients[c_idx].is_auth = 1;
                                    char *ok_msg = "Dang nhap thanh cong! Moi nhap lenh:\n";
                                    send(i, ok_msg, strlen(ok_msg), 0);
                                } else {
                                    char *err_msg = "Loi dang nhap. Tai khoan khong ton tai. Vui long thu lai:\n";
                                    send(i, err_msg, strlen(err_msg), 0);
                                }
                            } 

                            else {
                                char command[1200];

                                sprintf(command, "%s > out.txt 2>&1", buf); 
                                system(command);

                                FILE *f = fopen("out.txt", "r");
                                if (f) {
                                    char file_buf[2048];
                                    int bytes_read;
                                    while ((bytes_read = fread(file_buf, 1, sizeof(file_buf), f)) > 0) {
                                        send(i, file_buf, bytes_read, 0);
                                    }
                                    fclose(f);
                                }
                                char *prompt = "\n> ";
                                send(i, prompt, strlen(prompt), 0);
                            }
                        }
                    }
                }
            }
        }
    }
    close(listener);
    return 0;
}