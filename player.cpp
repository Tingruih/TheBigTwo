#include <iostream>
#include <vector>
#include <algorithm>
#include "player.h"
#include "card.h"

using namespace std;

Player::Player(int id , bool isHuman):id(id), score(0), isHuman(isHuman){}

void Player::clearCards(){
    cards.clear();
}

void Player::addCard(int cardID){
    cards.push_back(cardID);
}

void Player::removeCard(int index){
    if (index >= 1 && index <= static_cast<int>(cards.size())){
        cards.erase(cards.begin() + index - 1);
    }else{
        cout << "Card Index out of range !" << endl;
    }    
}

void Player::removeCardById(int cardID){
    vector<int>::iterator target = find(cards.begin(), cards.end(), cardID);
    if (target != cards.end()){
        cards.erase(target);
    }
}

void Player::removeCards(const vector<int> &selectedIndexes){
    for (int selectedIndex = static_cast<int>(selectedIndexes.size()) - 1 ; selectedIndex >= 0 ; selectedIndex--){
        removeCard(selectedIndexes[selectedIndex]);
    }
}

void Player::removeCardsById(const vector<int> &cardIDs){
    for (size_t cardIndex = 0 ; cardIndex < cardIDs.size() ; cardIndex++){
        removeCardById(cardIDs[cardIndex]);
    }
}

void Player::sortCards(){
    sort(cards.begin(),cards.end());
}

void Player::addScore(int point){
    score += point;
}

int Player::getScore()const{
    return score;
}

int Player::getId()const{
    return id;
}

bool Player::humanControlled()const{
    return isHuman;
}

const vector<int>& Player::getCards()const{
    return cards;
}

bool Player::isEmpty()const{
    return cards.empty();
}

bool Player::hasClub3()const{
    return find(cards.begin(), cards.end(), 0) != cards.end();
}

bool Player::hasCard(int cardID)const{
    return find(cards.begin(), cards.end(), cardID) != cards.end();
}
