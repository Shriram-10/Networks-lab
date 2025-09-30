#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <unistd.h>
#include <arpa/inet.h>

using namespace std;

vector<char> board(9, ' ');
int players[2]; // sockets of the two players
int currentPlayer = 0; // 0 or 1

void printBoard() {
    cout << "Current board:\n";
    for (int i = 0; i < 9; i++) {
        cout << (board[i] == ' ' ? '.' : board[i]);
        if ((i + 1) % 3 == 0) cout << "\n";
    }
}

string boardToString() {
    string s = "";
    for (int i = 0; i < 9; i++) {
        s += (board[i] == ' ' ? '.' : board[i]);
        if ((i + 1) % 3 == 0) s += "\n";
    }
    return s;
}

bool checkWin(char symbol) {
    int wins[8][3] = {
        {0,1,2},{3,4,5},{6,7,8},
        {0,3,6},{1,4,7},{2,5,8},
        {0,4,8},{2,4,6}
    };
    for (auto &w : wins) {
        if (board[w[0]]==symbol && board[w[1]]==symbol && board[w[2]]==symbol)
            return true;
    }
    return false;
}

bool boardFull() {
    for (char c : board) if (c==' ') return false;
    return true;
}

void sendToPlayer(int p, string msg) {
    send(players[p], msg.c_str(), msg.size(), 0);
}

void broadcast(string msg) {
    for (int i = 0; i < 2; i++) {
        sendToPlayer(i, msg);
    }
}

void gameLoop() {
    char symbols[2] = {'X', 'O'};
    broadcast("Game start! Player 1 is X, Player 2 is O.\n");

    while (true) {
        printBoard();
        string boardState = boardToString();
        broadcast("\n" + boardState + "\n");

        sendToPlayer(currentPlayer, "Your move (0-8): ");
        char buf[16];
        int n = recv(players[currentPlayer], buf, sizeof(buf)-1, 0);
        if (n <= 0) return;
        buf[n] = '\0';
        int move = atoi(buf);

        if (move < 0 || move >= 9 || board[move] != ' ') {
            sendToPlayer(currentPlayer, "Invalid move. Try again.\n");
            continue;
        }

        board[move] = symbols[currentPlayer];

        if (checkWin(symbols[currentPlayer])) {
            broadcast(boardToString());
            string msg = string("Player ") + (currentPlayer==0 ? "1 (X)" : "2 (O)") + " wins!\n";
            broadcast(msg);
            break;
        }

        if (boardFull()) {
            broadcast(boardToString());
            broadcast("It's a draw!\n");
            break;
        }

        currentPlayer = 1 - currentPlayer; // switch turn
    }
}

int main() {
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) { perror("socket"); return 1; }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(9002);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(listen_fd, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind"); return 1;
    }
    if (listen(listen_fd, 2) < 0) { perror("listen"); return 1; }

    cout << "Waiting for 2 players...\n";
    for (int i = 0; i < 2; i++) {
        sockaddr_in client_addr{};
        socklen_t len = sizeof(client_addr);
        players[i] = accept(listen_fd, (sockaddr*)&client_addr, &len);
        if (players[i] < 0) { perror("accept"); return 1; }
        cout << "Player " << i+1 << " connected.\n";
        string welcome = "Welcome Player " + to_string(i+1) + "\n";
        send(players[i], welcome.c_str(), welcome.size(), 0);
    }

    gameLoop();

    close(players[0]);
    close(players[1]);
    close(listen_fd);
    return 0;
}
