## Multiplayer-Trivia-Game-c

A multiplayer terminal-based trivia game written in C using TCP sockets, multiplexed I/O with select(), and a client-server architecture. Players connect to a central server, compete to answer trivia questions in real time, and receive live score updates through the terminal.

## Features
- Multiplayer client-server architecture
- Real-time trivia gameplay
- TCP socket communication
- Multiplexed I/O using select()
- Concurrent player handling
- Question database loaded from file
- Automatic score tracking
- Tie detection and winner announcement
- Configurable IP address and port via command-line flags
- Linux-based systems programming in C
- Tech Stack
- Language: C
- Networking: POSIX TCP sockets
- Concurrency Model: Event-driven I/O with select()
- Build System: Makefile
- Platform: Linux / Unix

## Architecture
The project consists of two separate programs:

### Server
The server:
- accepts incoming player connections
- loads trivia questions from a file
- broadcasts questions to clients
- receives player responses
- determines correctness
- tracks scores
- announces winners

### Client
The client:
- connects to the server
- sends player input
- listens for game updates
- handles asynchronous communication during gameplay

The system uses multiplexed I/O (select()) so the server can monitor multiple clients simultaneously without threading.

## Example Gameplay:

```
$ ./server
Welcome to 392 Trivia!

New connection detected!
Hi Alice!

New connection detected!
Hi Bob!

The game starts now!

Question 1: What city hosted the 2000 Olympic Games?
1: Tokyo
2: Beijing
3: Sydney
```
## Client terminal:
```
Question 1: What city hosted the 2000 Olympic Games?
Press 1: Tokyo
Press 2: Beijing
Press 3: Sydney
```

## Running the Project
In the server terminal:
```
#First run
make
./server
```
In the two additonal client terminals: 
```
#Then run
./client
```

Additional optional flags for the server:
```
./server [-f question_file] [-i IP_address] [-p port_number] [-h]
```
|Optional Flags | Flag	Description | 
|---------------|-------------------|
| -f |	Change defualt question file |
| -i	| Change defualt IP address | 
| -p	| Change defualt Port number |
| -h	| Change defulat Help menu |

## Future Work:
- support for more players
- leaderboard persistence
- timed questions
- colored terminal UI
- question categories
- chat functionality
- Docker support

## Author

**Ilay Ben-Shimon**  
[LinkedIn](www.linkedin.com/in/ilay-ben-shimon-71115a2b5) · [GitHub](https://github.com/ibenshimon)
