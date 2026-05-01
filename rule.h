#ifndef RULE_H
#define RULE_H
#include <vector>

const int SINGLE = 0; //單張
const int PAIR = 1; //一對
const int STRAIGHT = 2; //順子
const int FULLHOUSE = 3; //葫蘆
const int FOUROFAKIND = 4; //鐵支
const int STRAIGHTFLUSH = 5; //同花順
const int INVALID = -1; //牌型不成立
const int EMPTY = -2; //空的

struct Hand{
    int type;
    int compareRank;
    int compareSuit;
};

class Rule{
private:
    static bool isPair (const std::vector<int>& cards); //是否為一對
    static bool isStraight(const std::vector<int>& cards); //是否為順子
    static bool isFlush(const std::vector<int>& cards); //是否為同花順
    static bool isFullhouse(const std::vector<int>& cards); //是否為葫蘆
    static bool isFourOfAKind(const std::vector<int>& cards); //是否為鐵支
    static std::vector<int> getRanks(const std::vector<int>& cards);
    static std::vector<int>getSuits(const std::vector<int>& cards);
public :
    static Hand evaluate(const std::vector<int>& played); //找出桌上以及玩家打出的牌的牌型還有比較大小的關鍵
    static bool beat(const Hand& played , const Hand& table); //played 是否比 table 大
    static bool isValidFP(const std::vector<int>& played); //第一次打是否包含梅花三
};


#endif

/*
若一個物件全部都是static ，不用寫建構子
struct 和 class 的function合用 可以一次傳回多種資料

*/      