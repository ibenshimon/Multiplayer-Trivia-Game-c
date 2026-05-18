/* 
Name: Ilay Ben-Shimon
Pledge: I pledge my honor that I have abided by the Stevens Honor System
 */
#include <unistd.h>
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <arpa/inet.h>
#include <stdlib.h>

void parse_connect(int argc, char** argv, int* server_fd){
    int opt;
    char* port = "25555";
    char* ip = "127.0.0.1";

    while((opt = getopt(argc, argv, "f:i:p:h")) != -1){
        if (opt == -1) {
            continue;
        } else if(opt == 'h'){
            printf("Usage: %s [-f question_file] [-i IP_address] [-p port_number] [-h]\n\n", argv[0]);
            printf("    -i IP_address       Default to \"127.0.0.1\";\n");
            printf("    -p port_number      Default to 25555;\n");
            printf("    -h                  Display this help info.\n");
        } else if(opt == 'i'){
            ip = optarg;
        } else if(opt == 'p'){
            port = optarg;
        } else{
            printf("Error: Unknown option '-<%c>' received.\n", opt);
            exit(1);
        }
    }
    struct sockaddr_in server_addr;
    *server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (*server_fd < 0) {
        perror("socket");
        exit(1);
    }
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(ip);
    server_addr.sin_port = htons(atoi(port));
    if (connect(*server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        exit(1);
    }
}


int main(int argc, char* argv[]){
    

    int server_fd;
    parse_connect(argc, argv, &server_fd);

    fd_set read_fds;
    int server_socket = server_fd;
    while(1){
        FD_ZERO(&read_fds);
        FD_SET(server_socket, &read_fds);
        FD_SET(STDIN_FILENO, &read_fds);
        select(server_socket + 1, &read_fds, NULL, NULL, NULL);
        if (FD_ISSET(server_socket, &read_fds)) {
            char buffer[128];
            int bytes = recv(server_socket, buffer, sizeof(buffer), 0);
            if (bytes <= 0) {
                printf("Lost connection!\n");
                exit(1);
            }
            buffer[bytes] = '\0';
            printf("%s", buffer);
            fflush(stdout);
        }
        if(FD_ISSET(STDIN_FILENO, &read_fds)){
            char input[128];
            if (fgets(input, sizeof(input), stdin) != NULL) {
                send(server_socket, input, strlen(input), 0);
            }
        }
    }
}