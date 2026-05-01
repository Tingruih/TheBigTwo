#ifndef CARD_H
#define CARD_H
#include <string>
#include <vector>

class Card
{
public:
  static const std::string suit[4];  // 花色
  static const std::string rank[13]; // 點數
  int card[52];                      // 點數轉換成數字，拿來洗牌
  
  Card();
  void printCards(const std::vector<int> &pCards);
  void shuffle();
};
#endif