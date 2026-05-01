#include <iostream>
#include <vector>
#include <algorithm>

#include "rule.h"

using namespace std;

vector<int> Rule::getRanks(const vector<int>& cards){
    vector<int> ranks;
    for (size_t cardIndex = 0 ; cardIndex < cards.size() ; cardIndex++){
        ranks.push_back(cards[cardIndex] / 4); //cards[i] = cardID 三：rank = 0 四：rank = 1
    }
    return ranks;
}

vector<int> Rule::getSuits(const vector<int>& cards){
    vector<int> suits;
    for (size_t cardIndex = 0 ; cardIndex < cards.size() ; cardIndex++){
        suits.push_back(cards[cardIndex] % 4); // 0是梅花 1是菱形 2是愛心 3是桃花
    }
    return suits;
}

bool Rule::isPair(const vector<int>& cards){
    vector<int> ranks = getRanks(cards);
    if (ranks[0] == ranks [1]){
        return true;
    }else   return false;
}

bool Rule::isStraight(const vector<int>& cards){
    vector<int> ranks = getRanks(cards);
    sort(ranks.begin() , ranks.end());
    /*
         3 4 5 6 7 8 9 10 J Q  K  A  2
    rank:0 1 2 3 4 5 6 7  8 9 10 11 12
    特例： 
        當J為rank[0]時不成立
        當A為rank[3]時成立
    正常情況：
        rank[4]-rank[0] = 4
    */

    // 有重複的卡
    for (int i = 0 ; i < 4 ; i++){
        for (int j = i + 1 ; j < i + 2 ; j++){
            if (ranks[i] == ranks[j]){
                return false;
            }
        }
    }
    if (ranks[4] - ranks[0] == 4){ //連著的
        if (ranks == vector<int>{8,9,10,11,12}) return false; //JQKA2
        else   return true;
    }else{
        if (ranks == vector<int>{0,1,2,11,12})  return true; //A2345
        else    return false;
    }

}

bool Rule::isFlush(const vector<int>& cards){
    if (isStraight(cards)){
        vector<int>suits = getSuits(cards);
        for (int i = 0 ; i < 4 ; i++){
            if (suits[i] != suits[i+1]) return false;
        }
        return true;
    }else   return false;
}

bool Rule::isFullhouse(const vector<int>& cards){
    vector<int> ranks = getRanks(cards);
    sort(ranks.begin() , ranks.end());

    bool case1 = false; //AABBB
    bool case2 = false; //AAABB

    if (ranks[0] == ranks[1] && (ranks[2] == ranks[3] && ranks[3] == ranks[4]))   case1 = true;
    if ((ranks[0] == ranks[1] && ranks[1] == ranks[2]) && ranks[3] == ranks[4])   case2 = true;
    return case1||case2;
}

bool Rule::isFourOfAKind(const vector<int>& cards){
    vector<int> ranks = getRanks(cards);
    sort(ranks.begin() , ranks.end());

    bool case1 = false; //AAAAB
    bool case2 = false; //ABBBB

    if (ranks[0] == ranks[1] && ranks[1] == ranks[2] && ranks[2] == ranks[3])   case1 = true;
    if (ranks[1] == ranks[2] && ranks[2] == ranks[3] && ranks[3] == ranks[4])   case2 = true;
    return case1||case2;
}

Hand Rule::evaluate(const vector<int>& played){
    Hand result;
    vector<int> ranks = getRanks(played);
    vector<int> suits = getSuits(played);
    vector<pair<int,int>> cards;
    for (size_t cardIndex = 0 ; cardIndex < played.size() ; cardIndex++){
        cards.push_back({ranks[cardIndex],suits[cardIndex]});
    }
    sort(ranks.begin(), ranks.end());
    sort(suits.begin(), suits.end());

    //桌面上沒牌
    if (played.empty()){
        result.type = EMPTY;
        result.compareRank = EMPTY;
        result.compareSuit = EMPTY;
    }else if (played.size() == 1){
        result.type = SINGLE;
        result.compareRank = ranks[0];
        result.compareSuit = suits[0];
    }else if (played.size() == 2){
        if (isPair(played)){
            result.type = PAIR;
            result.compareRank = ranks[0];
            result.compareSuit = suits[1];
        }else{
            result.type = INVALID;
            result.compareRank = INVALID;
            result.compareSuit = INVALID;
        }
    }else if (played.size() == 5){
        if (isFlush(played)){
            result.type = STRAIGHTFLUSH;
            result.compareRank = (ranks[4] == 12 && ranks[3] == 11) ? ranks[2] : ranks[4]; // A2345特判：最大牌是5
            result.compareSuit = suits[4]; //花色都一樣 隨便選一張
        }else if (isFourOfAKind(played)){
            result.type = FOUROFAKIND;
            result.compareRank = ranks[1]; //AAAAB or ABBBB
            result.compareSuit = EMPTY; //不用比花色
        }else if (isFullhouse(played)){
            result.type = FULLHOUSE;
            result.compareRank = ranks[2]; //AAABB or AABBB
            result.compareSuit = EMPTY; //不用比花色
        }else if (isStraight(played)){
            sort(cards.begin(), cards.end());
            result.type = STRAIGHT;
            bool isA2345 = (ranks[4] == 12 && ranks[3] == 11); // A2345特判：最大牌是5而非2
            result.compareRank = isA2345 ? cards[2].first  : cards[4].first;
            result.compareSuit = isA2345 ? cards[2].second : cards[4].second;
        }else{
            result.type = INVALID;
            result.compareRank = INVALID;
            result.compareSuit = INVALID;
        }
    }else{
        result.type = INVALID;
        result.compareRank = INVALID;
        result.compareSuit = INVALID;
    }

    return result;
}

bool Rule::beat(const Hand& player, const Hand& table){
    //
    if (player.type != INVALID){ //先決條件 手上的牌要合法
        if (table.type == EMPTY){ //如果桌上是空的 什麼牌都可以出
            return true;
        }else{
            if (player.type != table.type){
                if (player.type >= STRAIGHT && table.type >= STRAIGHT){ //五張牌才可以互壓
                    return player.type > table.type;
                }else   return false;
            }else{ //牌型相同，先比 rank 再比 suit
                if (player.compareRank != table.compareRank){
                    return player.compareRank > table.compareRank; 
                }else   return player.compareSuit > table.compareSuit;
            }
        }
    }else   return false;
}

bool Rule::isValidFP(const vector<int>& played){
    for (size_t cardIndex = 0 ; cardIndex < played.size() ; cardIndex++){
        if (played[cardIndex] == 0) return true;
    }
    return false;
}