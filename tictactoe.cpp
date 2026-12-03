#include <iostream>
using namespace std;

char board[3][3]; // 3x3 Tic Tac Toe board

// Function to initialize the board
void resetBoard() {
    char start = '1';
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            board[i][j] = start++;
        }
    }
}

// Function to display the board
void displayBoard() {
    cout << "\n";
    cout << "     |     |     \n";
    cout << "  " << board[0][0] << "  |  " << board[0][1] << "  |  " << board[0][2] << "\n";
    cout << "_____|_____|_____\n";
    cout << "     |     |     \n";
    cout << "  " << board[1][0] << "  |  " << board[1][1] << "  |  " << board[1][2] << "\n";
    cout << "_____|_____|_____\n";
    cout << "     |     |     \n";
    cout << "  " << board[2][0] << "  |  " << board[2][1] << "  |  " << board[2][2] << "\n";
    cout << "     |     |     \n\n";
}

// Function to check if a cell is empty
bool isCellEmpty(int position) {
    char cell = '0' + position;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            if (board[i][j] == cell)
                return true;
    return false;
}

// Function to update the board
void makeMove(int position, char mark) {
    char cell = '0' + position;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i][j] == cell) {
                board[i][j] = mark;
                return;
            }
        }
    }
}

// Function to check for a win
bool checkWin(char mark) {
    // Check rows and columns
    for (int i = 0; i < 3; i++) {
        if ((board[i][0] == mark && board[i][1] == mark && board[i][2] == mark) ||
            (board[0][i] == mark && board[1][i] == mark && board[2][i] == mark))
            return true;
    }
    // Check diagonals
    if ((board[0][0] == mark && board[1][1] == mark && board[2][2] == mark) ||
        (board[0][2] == mark && board[1][1] == mark && board[2][0] == mark))
        return true;

    return false;
}

// Function to check if the board is full
bool isBoardFull() {
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            if (board[i][j] != 'X' && board[i][j] != 'O')
                return false;
    return true;
}

// Main game loop
void playGame() {
    int turn = 1; // Player 1 starts
    int choice;
    char mark;

    resetBoard();
    displayBoard();

    while (true) {
        mark = (turn % 2 == 1) ? 'X' : 'O';
        cout << "Player " << ((turn % 2 == 1) ? 1 : 2)
             << " (" << mark << "), enter a cell number (1-9): ";
        cin >> choice;

        if (cin.fail() || choice < 1 || choice > 9) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Invalid input! Please enter a number between 1 and 9.\n";
            continue;
        }

        if (!isCellEmpty(choice)) {
            cout << "Cell already taken! Try again.\n";
            continue;
        }

        makeMove(choice, mark);
        displayBoard();

        if (checkWin(mark)) {
            cout << "Player " << ((turn % 2 == 1) ? 1 : 2)
                 << " (" << mark << ") wins!\n";
            break;
        }

        if (isBoardFull()) {
            cout << "It's a draw!\n";
            break;
        }

        turn++;
    }
}

int main() {
    char again;
    cout << "===== TIC TAC TOE GAME =====\n";
    cout << "Player 1 -> X\n";
    cout << "Player 2 -> O\n";

    do {
        playGame();
        cout << "\nDo you want to play again? (y/n): ";
        cin >> again;
    } while (again == 'y' || again == 'Y');

    cout << "\nThanks for playing!\n";
    return 0;
}
