#ifndef PLAYER_H
#define PLAYER_H
#include <vector>
class Player{
    private:
        const int id;
        int score;
        std::vector<int> cards;
        const bool isHuman;
    public:
        Player(int id , bool isHuman);
        void clearCards();
        void addCard(int cardID);
        void removeCard(int index);
        void removeCardById(int cardID);
        void removeCards(const std::vector<int>& selectedIndexes);
        void removeCardsById(const std::vector<int>& cardIDs);

        int getScore()const;
        void addScore(int point);
        int getId()const;
        bool humanControlled()const;
        const std::vector<int>& getCards()const;

        void sortCards();

        bool isEmpty()const;
        bool hasClub3()const;
        bool hasCard(int cardID)const;
};


#endif