#include <iostream>
#include <random>
#include <algorithm>
#include <string>
#include <vector>
#include "card.h"
using namespace std;

const string Card::suit[4] = {"♣", "♦", "♥", "♠"};
const string Card::rank[13] = {"3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A", "2"};

Card::Card(){
  for (int i = 0; i < 52; i++){
    card[i] = i; // 0~3分別為梅花三 菱形三 愛心三 黑桃三，以此類推
  }
}


void Card::printCards(const vector<int> &pCards){
  int totalCards = pCards.size(); // .size() data type is size_t:無號整數，只能裝正數和零

  // 每一行七張牌
  for (int start = 0; start < totalCards; start += 7){ 
    string rowBuffer[7] = {"","","","","","",""};
    int end = min(start + 7, totalCards); // 防呆，最後一列可能不滿 7 張

    // 構成牌的七行
    for (int j = start; j < end; j++){ 
        int cardID = pCards[j];
        string s = suit[cardID % 4];
        string r = rank[cardID / 4];

        rowBuffer[0] += "┌───────┐ ";
        if (r == "10")
        {
          rowBuffer[1] += "│10     │ ";
          rowBuffer[5] += "│     10│ ";
        }
        else
        {
          rowBuffer[1] += "│ " + r + "     │ ";
          rowBuffer[5] += "│     " + r + " │ ";
        }
        rowBuffer[2] += "│   " + s + "   │ ";
        rowBuffer[3] += "│       │ ";
        rowBuffer[4] += "│   " + s + "   │ ";
        rowBuffer[6] += "└───────┘ ";
    }

    for (int j = 0; j < 7; j++){
      cout << rowBuffer[j] << endl;
    }
  }
}

void Card::shuffle(){
  random_device rd;
  mt19937 rng(rd());
  std::shuffle(card, card + 52, rng);
}