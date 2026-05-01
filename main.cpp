#include <iostream>

#include "gameManeger.h"

using namespace std;

int main(){
    int totalPlayer;
    int totalGame;

    bool flag = true;
    cout << "How many players in total?";
    while (flag){
        cin >> totalPlayer;
        if (totalPlayer < 2 || totalPlayer > 4) {
            cout << "Invalid Player's number, Please try again!";
            continue;
        }else break;
    }
    
    cout << "How mant games in total?";
    cin >> totalGame;

    GameManager game(totalPlayer, totalGame);
    game.start();
    game.printFinalRank();

    return 0;
}