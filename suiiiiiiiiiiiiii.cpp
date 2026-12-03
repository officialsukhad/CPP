#include <iostream>
using namespace std;

char board[3][3];

void displayBoard(char board[3][3])
{
    cout << "  " << board[0][0] << " | " << board[0][1] << " | " << board[0][2] << " \n";
    cout << " ---+---+---\n";
    cout << "  " << board[1][0] << " | " << board[1][1] << " | " << board[1][2] << " \n";
    cout << " ---+---+---\n";
    cout << "  " << board[2][0] << " | " << board[2][1] << " | " << board[2][2] << " \n";
}

void resetBoard()
{
    char state = '1';
    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            board[i][j] = state++;
        }
    }
}

void playerInput(int choice,char mark){
    char cell = '0' + choice;
    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (board[i][j] == cell)
            {
                board[i][j] = mark;
            }
            
        }
        
    }
    
}

int main()
{
    bool game_state = true;
    int choice,player=1;
    char mark;
    cout << "===== TIC TAC TOE GAME =====\n";
    cout << "Player 1 -> X\n";
    cout << "Player 2 -> O\n";


    while (game_state)
    {
        resetBoard();
        mark = (1%2==0)?'O':'X';
        cout<<mark<<" Turn's"<<endl<<"Enter Your Choice (1-9): ";
        displayBoard(board);
        cin>>choice;
        playerInput(choice,mark);
        displayBoard(board);
        
    }
    

    return 0;
}