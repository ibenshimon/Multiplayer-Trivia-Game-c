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
#define MAX_CONN 2
#define MAX_PLAYERS 2

typedef struct Entry {
        char prompt[1024];
        char options[3][50];
        int answer_idx;
    } Entry;

typedef struct Player {
    int fd;
    int score;
    char name[128];
} Player;

int read_questions(struct Entry* arr, char* filename) {
    int count = 0;
    FILE* fd = fopen(filename, "r");
    if (fd == NULL) {
        perror("open");
        return -1;
    }

    char buffer[1024];
    while (count < 50 && fgets(buffer, sizeof(buffer), fd)) {
        if (buffer[0] == '\n' || buffer[0] == '\r') continue;

        strncpy(arr[count].prompt, buffer, sizeof(arr[count].prompt) - 1);
        arr[count].prompt[strcspn(arr[count].prompt, "\r\n")] = 0;
        if (fgets(buffer, sizeof(buffer), fd)) {
            buffer[strcspn(buffer, "\r\n")] = 0;
            char *text = strtok(buffer, " ");
            for(int i=0; i<3 && text != NULL; i++) {
                strncpy(arr[count].options[i], text ? text : buffer, sizeof(arr[count].options[i]) - 1);
                arr[count].options[i][sizeof(arr[count].options[i]) - 1] = '\0';
                text = strtok(NULL, " ");
            }
        }
        
        if (fgets(buffer, sizeof(buffer), fd)) {
            buffer[strcspn(buffer, "\r\n")] = 0;
            arr[count].answer_idx = -1;
            for (int i = 0; i < 3; i++) {
                if (strcmp(arr[count].options[i], buffer) == 0) {
                    arr[count].answer_idx = i;
                    break;
                }
            }
        }
        count++;
    }
    fclose(fd);
    return count;
}

int prep_fds( fd_set* active_fds, int server_fd, int* client_fds ) {
    FD_ZERO(active_fds);
    FD_SET(server_fd, active_fds);

    int max_fd = server_fd;

    for (int i = 0; i < MAX_CONN; i ++) {
        if (client_fds[i] > -1)
            FD_SET(client_fds[i], active_fds);
        if (client_fds[i] > max_fd)
            max_fd = client_fds[i];
    }

    return max_fd;
}

int main(int argc, char* argv[]){
    int opt;
    char* filename = "questions.txt";
    char* port = "25555";
    char* ip = "127.0.0.1";

    while((opt = getopt(argc, argv, "f:i:p:h")) != -1){
        
        if (opt == -1) {
            continue;
        } else if(opt == 'h'){
            printf("Usage: %s [-f question_file] [-i IP_address] [-p port_number] [-h]\n\n", argv[0]);
            printf("    -f question_file    Default to \"qshort.txt\";\n");
            printf("    -i IP_address       Default to \"127.0.0.1\";\n");
            printf("    -p port_number      Default to 25555;\n");
            printf("    -h                  Display this help info.\n");
            return 0;
        } else if (opt == 'f'){
            filename = optarg;
        } else if(opt == 'i'){
            ip = optarg;
        } else if(opt == 'p'){
            port = optarg;
        } else{
            printf("Error: Unknown option '-<%c>' received.\n", opt);
            exit(1);
        }
    }
    struct Entry entries[50];
    int files_read = read_questions(entries, filename);
    if (files_read < 0) {
        fprintf(stderr, "Error: Failed to read questions from file '%s'.\n", filename);
        exit(1);
    }

    //Creating the server
    int server_fd;
    struct sockaddr_in server_addr;
    struct sockaddr_in in_addr;
    socklen_t addr_size = sizeof(in_addr);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return 1;
    }
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(ip);
    server_addr.sin_port = htons(atoi(port));

    int optval = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval)) < 0) {
        perror("setsockopt");
        return 1;
    }

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        return 1;
    }
    if (listen(server_fd, 5) < 0) {
        perror("listen");
        return 1;
    }else{
        printf("Welcome to 392 Trivia!\n");
    }
    fd_set active_fds;
    int client_fds[MAX_CONN];
    int nconn = 0;
    for(int i = 0; i < MAX_CONN; i++){
        client_fds[i] = -1;
    }
    struct Player players[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; i++) {
        players[i].fd = -1;
        players[i].score = 0;
        memset(players[i].name, 0, sizeof(players[i].name));
    }

    int current_question = 0;
    int answers_received = 0;
    while (1) {
        int max_fd = prep_fds(&active_fds, server_fd, client_fds);
        if (select(max_fd + 1, &active_fds, NULL, NULL, NULL) < 0) {
            perror("select");
            break;
        }

        if (FD_ISSET(server_fd, &active_fds)) {
            int in_fd = accept(server_fd, (struct sockaddr*)&in_addr, &addr_size);
            if (nconn >= MAX_CONN) {
                printf("Max connection reached!\n");
                close(in_fd);
            } else {
                printf("New connection detected!\n");
                client_fds[nconn] = in_fd;
                players[nconn].fd = in_fd;
                players[nconn].score = 0;
                send(in_fd, "Please type your name: ", 24, 0);
                nconn++;
            }
        }

        for (int i = 0; i < nconn; i++) {
            if (FD_ISSET(players[i].fd, &active_fds)) {
                char buffer[1024];
                int bytes = recv(players[i].fd, buffer, sizeof(buffer) - 1, 0);

                if (bytes <= 0) {
                    printf("Lost connection!\n");
                    exit(1);
                }
                buffer[bytes] = '\0';

                if (strlen(players[i].name) == 0) {
                    strtok(buffer, "\r\n");
                    strncpy(players[i].name, buffer, 127);
                    char welcome_msg[140];
                    sprintf(welcome_msg, "Hi %s!\n", players[i].name);
                    send(players[i].fd, welcome_msg, strlen(welcome_msg), 0);
                    int ready_count = 0;
                    for(int j=0; j<nconn; j++) {
                        if(strlen(players[j].name) > 0) ready_count++;
                    }
                    if (nconn == MAX_CONN && ready_count == MAX_CONN) {
                        printf("The game starts now!\n");
                        printf("Question %d: %s\n1: %s\n2: %s\n3: %s\n",
                                current_question + 1, entries[current_question].prompt,
                                entries[current_question].options[0], entries[current_question].options[1],
                                entries[current_question].options[2]);
                        char q_msg[2048];
                        sprintf(q_msg, "Question %d: %s\nPress 1: %s\nPress 2: %s\nPress 3: %s\n",
                                current_question + 1, entries[current_question].prompt,
                                entries[current_question].options[0], entries[current_question].options[1],
                                entries[current_question].options[2]);
                        for(int j=0; j<nconn; j++) send(players[j].fd, q_msg, strlen(q_msg), 0);
                        answers_received= 0;
                    }
                } else {
                    int choice = atoi(buffer);
                    if (choice == (entries[current_question].answer_idx + 1)) {
                        players[i].score += 1;
                    } else {
                        players[i].score -= 1;
                    }
                    answers_received++;

                    if (answers_received >= nconn) {
                        char ans_msg[1024];
                        snprintf(ans_msg, sizeof(ans_msg), "Correct answer: %s\n",
                                entries[current_question].options[entries[current_question].answer_idx]);
                        printf("%s", ans_msg);
                        for(int j=0; j<nconn; j++) send(players[j].fd, ans_msg, strlen(ans_msg), 0);

                        current_question++;
                        answers_received = 0;

                        if (current_question >= files_read) {
                            int top = -100;
                            for(int j=0; j<nconn; j++) if(players[j].score > top) top = players[j].score;
                            for(int j=0; j<nconn; j++) if(players[j].score == top) {
                                char congrats_msg[140];
                                sprintf(congrats_msg, "Congrats, %s!\n", players[j].name);
                                printf("%s", congrats_msg);
                                send(players[j].fd, congrats_msg, strlen(congrats_msg), 0);
                            }
                            exit(0);
                        } else {
                            printf("Question %d: %s\n1: %s\n2: %s\n3: %s\n",
                                    current_question + 1, entries[current_question].prompt,
                                    entries[current_question].options[0], entries[current_question].options[1],
                                    entries[current_question].options[2]);
                            char next_q[2048];
                            sprintf(next_q, "Question %d: %s\nPress 1: %s\nPress 2: %s\nPress 3: %s\n",
                                    current_question + 1, entries[current_question].prompt,
                                    entries[current_question].options[0], entries[current_question].options[1],
                                    entries[current_question].options[2]);
                            for(int j=0; j<nconn; j++) send(players[j].fd, next_q, strlen(next_q), 0);
                        }
                    }
                }
            }
        }
    }
    return 0;
}