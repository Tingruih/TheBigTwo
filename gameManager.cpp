#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include "gameManeger.h"
#include "bot.h"
#include "card.h"
#include "player.h"
#include "rule.h"

using namespace std;

namespace{
    string toLowerCase(string text){
        for (size_t charIndex = 0 ; charIndex < text.size() ; charIndex++){
            text[charIndex] = static_cast<char>(tolower(static_cast<unsigned char>(text[charIndex])));
        }
        return text;
    }

    string cardToString(int cardID){
        return Card::suit[cardID % 4] + Card::rank[cardID / 4];
    }

    string handTypeName(int type){
        if (type == SINGLE) return "Single";
        if (type == PAIR) return "Pair";
        if (type == STRAIGHT) return "Straight";
        if (type == FULLHOUSE) return "Full house";
        if (type == FOUROFAKIND) return "Four of a kind";
        if (type == STRAIGHTFLUSH) return "Straight flush";
        if (type == EMPTY) return "Empty";
        return "Invalid";
    }

    bool containsId(const vector<int>& ids, int target){
        return find(ids.begin(), ids.end(), target) != ids.end();
    }

    int getRankPlace(const vector<int>& rankList, int playerID){
        for (size_t rankIndex = 0 ; rankIndex < rankList.size() ; rankIndex++){
            if (rankList[rankIndex] == playerID){
                return static_cast<int>(rankIndex) + 1;
            }
        }
        return static_cast<int>(rankList.size()) + 1;
    }

    int nextActivePlayerID(const vector<Player>& players, int currentPlayerID){
        if (players.empty()) return -1;

        int totalPlayers = static_cast<int>(players.size());
        for (int step = 1 ; step <= totalPlayers ; step++){
            int candidateID = ((currentPlayerID - 1 + step) % totalPlayers) + 1;
            if (!players[candidateID - 1].isEmpty()){
                return candidateID;
            }
        }

        return -1;
    }

    int activePlayerCount(const vector<Player>& players){
        int count = 0;
        for (size_t playerIndex = 0 ; playerIndex < players.size() ; playerIndex++){
            if (!players[playerIndex].isEmpty()){
                count++;
            }
        }
        return count;
    }
}


GameManager::GameManager(int totalPlayers, int totalGames){
    for (int i = 0 ; i < totalPlayers ; i++){
        int id = i + 1;
        if (id == 1){
            players.push_back(Player(id , true));
        }else{
            players.push_back(Player(id , false));
        }
        passState.push_back(false);
    }
    GameManager::totalGames = totalGames;
    GameManager::totalPlayers = totalPlayers;
    currentGame = 1;
    currentRound = 1;
    roundActionCount = 0;
    firstPlayDone = false;
    currentPlayerID = 1;
    startingPlayerID = 1;
    tableHand = Rule::evaluate(table);
}

void GameManager::dealCards(){
    Card newDeck;
    deck = newDeck;
    deck.shuffle();
    int base = 52 / totalPlayers;
    int cardIndex = 0;

    for (int i = 0 ; i < totalPlayers ; i++){
        players[i].clearCards();
    }

    if (totalPlayers == 3 && deck.card[51] == 0)    swap(deck.card[51], deck.card[0]); //如果最後一張牌是梅花三 與第一張牌交換

    for (int i = 0 ; i < totalPlayers ; i++){
        for (int j = 0 ; j < base ; j++){
            players[i].addCard(deck.card[cardIndex++]);
        }
    }
    //處理三個人的情況 把最後一張牌分給有梅花三的
    if (totalPlayers == 3){
        for (int i = 0 ; i < 3 ; i++){
            if (players[i].hasClub3()){
                players[i].addCard(deck.card[51]);
                break;
            }
        }
    }
    
    for (int i = 0 ; i < totalPlayers ; i++){
        players[i].sortCards();
    }
}

void GameManager::clearTable(){
    table.clear();
    tableHand = Rule::evaluate(table);
    for (size_t playerIndex = 0 ; playerIndex < passState.size() ; playerIndex++){
        passState[playerIndex] = false;
    }
}

void GameManager::printTable(){
    cout << "Table: ";
    if (table.empty()){
        cout << "empty" << endl;
        return;
    }

    cout << handTypeName(tableHand.type)
         << " (last played by Player " << startingPlayerID << ")" << endl;
    deck.printCards(table);
}

void GameManager::printHand(const Player& player){
    const vector<int>& cards = player.getCards();

    cout << "Player " << player.getId() << " hand:" << endl;
    deck.printCards(cards);

    for (size_t cardIndex = 0 ; cardIndex < cards.size() ; cardIndex++){
        cout << cardIndex + 1 << ":" << cardToString(cards[cardIndex]);
        if (cardIndex + 1 < cards.size()){
            cout << "  ";
        }
    }
    cout << endl;
}

void GameManager::findStartPlayer(){
    for (int i = 0 ; i < totalPlayers ; i++){
        if (players[i].hasClub3()){
            startingPlayerID = players[i].getId();
            currentPlayerID = startingPlayerID;
        }
    }
}

void GameManager::printRoundInfo(){
    cout << endl;
    cout << "========== Game " << currentGame << " / " << totalGames
         << ", Round " << currentRound << " ==========" << endl;
    cout << "Current player: Player " << currentPlayerID << endl;
}

void GameManager::printRoundScore(){
    cout << endl;
    cout << "Game " << currentGame << " ranking:" << endl;
    for (size_t rankIndex = 0 ; rankIndex < roundRank.size() ; rankIndex++){
        cout << rankIndex + 1 << ". Player " << roundRank[rankIndex] << endl;
    }

    cout << "Scores:" << endl;
    for (int i = 0 ; i < totalPlayers ; i++){
        cout << "Player " << players[i].getId() << ": " << players[i].getScore() << endl;
    }
}

bool GameManager::gameFinish(){
    return roundRank.size() >= static_cast<size_t>(totalPlayers - 1);
}

bool GameManager::shouldClearTable(){
    if (table.empty()){
        return false;
    }

    int activePlayers = 0;
    int passPlayers = 0;
    for (int i = 0 ; i < totalPlayers ; i++){
        if (!players[i].isEmpty()){
            activePlayers++;
            if (passState[i]){
                passPlayers++;
            }
        }
    }

    if (activePlayers <= 1){
        return true;
    }

    return passPlayers >= activePlayers - 1;
}

bool GameManager::isLegalPlay(const vector<int>& played){
    if (played.empty()){
        return tableHand.type != EMPTY;
    }

    Hand playedHand = Rule::evaluate(played);
    if (playedHand.type == INVALID){
        return false;
    }

    if (!firstPlayDone && !Rule::isValidFP(played)){
        return false;
    }

    return Rule::beat(playedHand, tableHand);
}

void GameManager::applyPlay(int playerID, const vector<int>& played){
    Player& player = players[playerID - 1];
    player.removeCardsById(played);

    table = played;
    sort(table.begin(), table.end());
    tableHand = Rule::evaluate(table);
    startingPlayerID = playerID;
    firstPlayDone = true;

    cout << "Player " << playerID << " plays " << handTypeName(tableHand.type) << ": ";
    for (size_t cardIndex = 0 ; cardIndex < table.size() ; cardIndex++){
        cout << cardToString(table[cardIndex]);
        if (cardIndex + 1 < table.size()){
            cout << " ";
        }
    }
    cout << endl;

    if (player.isEmpty() && !containsId(roundRank, playerID)){
        roundRank.push_back(playerID);
        cout << "Player " << playerID << " finished." << endl;
    }
}

void GameManager::finishTurn(){
    int activePlayers = activePlayerCount(players);
    if (activePlayers <= 0){
        return;
    }

    roundActionCount++;
    if (roundActionCount >= activePlayers){
        currentRound++;
        roundActionCount = 0;
    }
}

void GameManager::clearTableAndSetNextPlayer(){
    int nextLeaderID = startingPlayerID;
    cout << "All other players passed. Table cleared." << endl;
    clearTable();

    if (nextLeaderID >= 1 && nextLeaderID <= totalPlayers && !players[nextLeaderID - 1].isEmpty()){
        currentPlayerID = nextLeaderID;
    }else{
        currentPlayerID = nextActivePlayerID(players, nextLeaderID);
    }
}

void GameManager::startGame(){
    resetGame();
    dealCards();
    findStartPlayer();

    cout << endl;
    cout << "========== Start Game " << currentGame << " ==========" << endl;
    cout << "Player " << startingPlayerID << " has " << cardToString(0) << " and starts." << endl;
    cout << "Play order: ";
    for (int step = 0 ; step < totalPlayers ; step++){
        int playerID = ((startingPlayerID - 1 + step) % totalPlayers) + 1;
        if (step > 0){
            cout << " -> ";
        }
        cout << "Player " << playerID;
    }
    cout << endl;

    while (!gameFinish()){
        if (currentPlayerID == -1){
            break;
        }

        if (shouldClearTable()){
            clearTableAndSetNextPlayer();
            continue;
        }

        Player& currentPlayer = players[currentPlayerID - 1];
        if (currentPlayer.isEmpty()){
            currentPlayerID = nextActivePlayerID(players, currentPlayerID);
            continue;
        }

        if (!table.empty() && passState[currentPlayerID - 1]){
            cout << "Player " << currentPlayerID << " already passed and waits for the table to clear." << endl;
            finishTurn();
            currentPlayerID = nextActivePlayerID(players, currentPlayerID);
            continue;
        }

        printRoundInfo();
        printTable();

        vector<int> played;
        if (currentPlayer.humanControlled()){
            played = getHumanPlay(currentPlayer);
        }else{
            played = getBotPlay(currentPlayer);
        }

        if (played.empty()){
            passState[currentPlayerID - 1] = true;
            cout << "Player " << currentPlayerID << " passes." << endl;
            finishTurn();

            if (shouldClearTable()){
                clearTableAndSetNextPlayer();
            }else{
                currentPlayerID = nextActivePlayerID(players, currentPlayerID);
            }
        }else{
            applyPlay(currentPlayerID, played);
            finishTurn();
            if (shouldClearTable()){
                clearTableAndSetNextPlayer();
            }else{
                currentPlayerID = nextActivePlayerID(players, currentPlayerID);
            }
        }
    }

    for (int i = 0 ; i < totalPlayers ; i++){
        int playerID = players[i].getId();
        if (!containsId(roundRank, playerID)){
            roundRank.push_back(playerID);
        }
    }

    assignScore();
}

void GameManager::resetGame(){
    roundRank.clear();
    clearTable();
    currentRound = 1;
    roundActionCount = 0;
    firstPlayDone = false;
    currentPlayerID = 1;
    startingPlayerID = 1;
}

vector<int> GameManager::getHumanPlay(const Player& player){
    const vector<int>& cards = player.getCards();

    while (true){
        printHand(player);
        cout << "Enter card indexes separated by spaces";
        if (tableHand.type != EMPTY){
            cout << " or pass";
        }
        cout << ": ";

        string line;
        getline(cin >> ws, line);
        string lowered = toLowerCase(line);

        if (lowered == "pass"){
            if (tableHand.type == EMPTY){
                cout << "You cannot pass when the table is empty." << endl;
                continue;
            }
            return vector<int>();
        }

        istringstream input(line);
        vector<int> selectedCards;
        vector<bool> used(cards.size(), false);
        bool validInput = true;
        int index = 0;

        while (input >> index){
            if (index < 1 || index > static_cast<int>(cards.size()) || used[index - 1]){
                validInput = false;
                break;
            }

            used[index - 1] = true;
            selectedCards.push_back(cards[index - 1]);
        }

        if (!input.eof()){
            validInput = false;
        }

        if (!validInput || selectedCards.empty()){
            cout << "Invalid input. Please enter unique card indexes." << endl;
            continue;
        }

        if (!isLegalPlay(selectedCards)){
            cout << "Illegal play. Please choose another set of cards." << endl;
            continue;
        }

        return selectedCards;
    }
}

vector<int> GameManager::getBotPlay(const Player& player){
    Bot bot(player);
    return bot.choosePlay(tableHand, !firstPlayDone);
}

void GameManager::assignScore(){
    for (size_t rankIndex = 0 ; rankIndex < roundRank.size() ; rankIndex++){
        int point = 4 - static_cast<int>(rankIndex);
        if (point < 0){
            point = 0;
        }
        players[roundRank[rankIndex] - 1].addScore(point);
    }
}

void GameManager::start(){
    for (currentGame = 1 ; currentGame <= totalGames ; currentGame++){
        startGame();
        printRoundScore();
    }
}

void GameManager::printFinalRank(){
    vector<int> order;
    for (int i = 0 ; i < totalPlayers ; i++){
        order.push_back(i);
    }

    sort(order.begin(), order.end(), [this](int left, int right){
        if (players[left].getScore() != players[right].getScore()){
            return players[left].getScore() > players[right].getScore();
        }

        int leftPlace = getRankPlace(roundRank, players[left].getId());
        int rightPlace = getRankPlace(roundRank, players[right].getId());
        if (leftPlace != rightPlace){
            return leftPlace < rightPlace;
        }

        return players[left].getId() < players[right].getId();
    });

    cout << endl;
    cout << "========== Final Rank ==========" << endl;
    for (size_t rankIndex = 0 ; rankIndex < order.size() ; rankIndex++){
        int playerIndex = order[rankIndex];
        cout << rankIndex + 1 << ". Player " << players[playerIndex].getId()
               << " - Score: " << players[playerIndex].getScore()
               << " (last game place: " << getRankPlace(roundRank, players[playerIndex].getId()) << ")" << endl;
    }
}
