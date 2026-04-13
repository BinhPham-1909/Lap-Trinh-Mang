#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include <time.h>

#define MAX_CLIENTS 64

typedef struct {
    int fd;
    int is_logged_in; 
    char id[32];
    char name[64];
} ClientInfo;

// Hàm lấy thời gian hiện tại theo format đề bài
void get_current_time(char *time_str) {
    time_t rawtime;
    struct tm *info;
    time(&rawtime);
    info = localtime(&rawtime);
    strftime(time_str, 80, "%Y/%m/%d %I:%M:%S%p", info);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Sai cu phap! Su dung: %s <port>\n", argv[0]);
        return 1;
    }

    int port = atoi(argv[1]);
    int listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == -1) {
        perror("socket() failed");
        return 1;
    }

    int opt = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (bind(listener, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("Loi bind");
        close(listener);
        return 1;
    }

    if (listen(listener, 5) < 0) {
        perror("Loi listen");
        close(listener);
        return 1;
    }

    printf("Chat Server dang lang nghe o cong %d...\n", port);

    ClientInfo clients[MAX_CLIENTS] = {0};
    fd_set master_set, read_set;
    FD_ZERO(&master_set);
    FD_SET(listener, &master_set);
    int max_fd = listener;

    char buf[1024];

    while (1) {
        read_set = master_set;
        
        if (select(max_fd + 1, &read_set, NULL, NULL, NULL) < 0) {
            perror("Loi select");
            break;
        }


        for (int i = 0; i <= max_fd; i++) {
            if (FD_ISSET(i, &read_set)) {
                
                // 1. CÓ CLIENT MỚI KẾT NỐI
                if (i == listener) {
                    int new_client = accept(listener, NULL, NULL);
                    if (new_client != -1) {
                        FD_SET(new_client, &master_set);
                        if (new_client > max_fd) max_fd = new_client;
                        for (int j = 0; j < MAX_CLIENTS; j++) {
                            if (clients[j].fd == 0) {
                                clients[j].fd = new_client;
                                clients[j].is_logged_in = 0;
                                break;
                            }
                        }

                        char *prompt = "Vui long nhap theo cu phap: client_id: client_name\n";
                        send(new_client, prompt, strlen(prompt), 0);
                        printf("Co client moi ket noi: %d\n", new_client);
                    }
                } 

                else {
                    int n_recv = recv(i, buf, sizeof(buf) - 1, 0);
                    
                    if (n_recv <= 0) {

                        printf("Client %d da ngat ket noi.\n", i);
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
                            if (clients[c_idx].is_logged_in == 0) {
                                char temp_id[32], temp_name[64];
                                // Parse chuỗi lấy ID và Name
                                if (sscanf(buf, "%31[^:]: %63[^\n]", temp_id, temp_name) == 2) {
                                    strcpy(clients[c_idx].id, temp_id);
                                    strcpy(clients[c_idx].name, temp_name);
                                    clients[c_idx].is_logged_in = 1;
                                    
                                    char *ok_msg = "Dang nhap thanh cong! Ban co the chat.\n";
                                    send(i, ok_msg, strlen(ok_msg), 0);
                                    printf("Client %d dang nhap voi ID: %s\n", i, temp_id);
                                } else {
                                    char *err_msg = "Sai cu phap. Vui long nhap lai: client_id: client_name\n";
                                    send(i, err_msg, strlen(err_msg), 0);
                                }
                            } 
                            else {
                                char time_str[80];
                                get_current_time(time_str);
                                char send_buf[2048];
                                snprintf(send_buf, sizeof(send_buf), "%s %s: %s\n", time_str, clients[c_idx].id, buf);
                                for (int j = 0; j < MAX_CLIENTS; j++) {
                                    if (clients[j].fd != 0 && clients[j].fd != i && clients[j].is_logged_in == 1) {
                                        send(clients[j].fd, send_buf, strlen(send_buf), 0);
                                    }
                                }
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