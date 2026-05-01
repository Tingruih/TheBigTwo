#ifndef GAMEMANAGER_H
#define GAMEMANAGER_H

#include <vector>

#include "card.h"
#include "player.h"
#include "rule.h"

class GameManager{
private:
    std::vector<Player> players; //玩家物件陣列
    std::vector<int> roundRank; //每回合的排名，裡面存ID 用pushback if player.isEmpty 第0格是第一名 
    int totalGames; //總共局數
    int totalPlayers; //玩家總數
    int currentGame; // 第幾局
    int currentRound; //每一局的第幾回合 新一局開始currentRound重置為1
    int roundActionCount; //目前round中已經輪過幾位玩家
    bool firstPlayDone; //每局第一手是否已經完成
    int currentPlayerID; // 現在出牌的玩家ID
    int startingPlayerID; // 有梅花三的玩家ID
    Card deck;
    Hand tableHand; //table 的Hand型態
    std::vector<bool> passState; //放每個玩家的pass狀態 id-1 -> true/false
    std::vector<int> table; //存放table cardIDs
    
    void dealCards(); //發牌給所有玩家
    void clearTable();
    void printTable();
    void printHand(const Player& player); //印出手牌
    void printRoundInfo(); //輸出第幾局第幾回合
    void printRoundScore(); //在每一局結束輸出每位玩家的分數
    bool gameFinish(); //判斷其餘玩家是否都出完牌
    bool shouldClearTable(); //其他玩家都pass 就 clear table
    bool isLegalPlay(const std::vector<int>& played); // 出牌合法？
    void applyPlay(int playerID, const std::vector<int>& played); 
    void finishTurn();
    void clearTableAndSetNextPlayer();
    void findStartPlayer(); //找梅花三的玩家
    void startGame(); //開始每一局新遊戲
    void resetGame();//重置狀態
    std::vector<int> getHumanPlay(const Player& player); //cardIndex
    std::vector<int> getBotPlay(const Player& player); //cardID
    void assignScore();

public:
    GameManager(int totalPlayers, int totalGames);
    void start();
    void printFinalRank();

};


#endif

/*
evaluate -> beat -> removeCards

*/