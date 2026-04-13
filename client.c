#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/select.h>

int main(int argc, char *argv[]) {
    
    if (argc != 3) {
        printf("Sai cu phap!\n");
        printf("Su dung: %s <IP Server> <Port>\n", argv[0]);
        return 1;
    }

    char *ip = argv[1];
    int port = atoi(argv[2]);

    
    int sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == -1) {
        perror("socket() failed");
        return 1;
    }

    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(ip);
    server_addr.sin_port = htons(port);

    
    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect() failed");
        close(sock);
        return 1;
    }

    printf("Da ket noi thanh cong den %s:%d\n", ip, port);

    fd_set read_set;
    char buf[2048];

   
    while (1) {
        FD_ZERO(&read_set);
        FD_SET(STDIN_FILENO, &read_set); 
        FD_SET(sock, &read_set);         

        int max_fd = (sock > STDIN_FILENO) ? sock : STDIN_FILENO;

        if (select(max_fd + 1, &read_set, NULL, NULL, NULL) < 0) {
            perror("select() failed");
            break;
        }

        if (FD_ISSET(sock, &read_set)) {
            int n_recv = recv(sock, buf, sizeof(buf) - 1, 0);
            if (n_recv <= 0) {
                printf("\nServer da ngat ket noi.\n");
                break;
            }
            buf[n_recv] = '\0';
            
            printf("%s", buf);
            fflush(stdout);
        }
        if (FD_ISSET(STDIN_FILENO, &read_set)) {
            if (fgets(buf, sizeof(buf), stdin) != NULL) {
                send(sock, buf, strlen(buf), 0);
            }
        }
    }

    close(sock);
    return 0;
}