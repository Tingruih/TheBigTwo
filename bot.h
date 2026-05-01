#ifndef BOT_H
#define BOT_H

#include <vector>

#include "player.h"
#include "rule.h"

class Bot : public Player{
public:
	Bot(const Player& player);
	std::vector<int> choosePlay(const Hand& tableHand, bool firstPlay)const;
};

#endif
