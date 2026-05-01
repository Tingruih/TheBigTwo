#include <algorithm>
#include <vector>

#include "bot.h"

using namespace std;

namespace{
	int getCardRank(int cardID){
		return cardID / 4;
	}

	bool hasRank(const vector<int>& cards, int rank){
		for (size_t i = 0 ; i < cards.size() ; i++){
			if (getCardRank(cards[i]) == rank){
				return true;
			}
		}
		return false;
	}

	int tableCardCount(const Hand& tableHand){
		if (tableHand.type == SINGLE){
			return 1;
		}
		if (tableHand.type == PAIR){
			return 2;
		}
		if (tableHand.type == EMPTY){
			return 0;
		}
		return 5;
	}

	bool canPlay(const vector<int>& candidate, const Hand& tableHand, bool firstPlay){
		Hand candidateHand = Rule::evaluate(candidate);
		if (candidateHand.type == INVALID){
			return false;
		}

		if (firstPlay && !Rule::isValidFP(candidate)){
			return false;
		}

		if (tableHand.type == EMPTY){
			return true;
		}

		return Rule::beat(candidateHand, tableHand);
	}

	bool isWeaker(const vector<int>& leftCards, const vector<int>& rightCards){
		Hand left = Rule::evaluate(leftCards);
		Hand right = Rule::evaluate(rightCards);

		if (left.type != right.type){
			return left.type < right.type;
		}
		if (left.compareRank != right.compareRank){
			return left.compareRank < right.compareRank;
		}
		return left.compareSuit < right.compareSuit;
	}

	void updateBest(vector<int>& best, const vector<int>& candidate){
		if (best.empty() || isWeaker(candidate, best)){
			best = candidate;
		}
	}
}

Bot::Bot(const Player& player):Player(player.getId(), false){
	const vector<int>& cards = player.getCards();
	for (size_t i = 0 ; i < cards.size() ; i++){
		addCard(cards[i]);
	}
	sortCards();
}

vector<int> Bot::choosePlay(const Hand& tableHand, bool firstPlay)const{
	const vector<int>& cards = getCards();
	vector<int> best;

	if (cards.empty()){
		return best;
	}

	if (tableHand.type == EMPTY){
		int smallestRank = getCardRank(cards[0]);

		for (size_t a = 0 ; a < cards.size() ; a++){
			for (size_t b = a + 1 ; b < cards.size() ; b++){
				for (size_t c = b + 1 ; c < cards.size() ; c++){
					for (size_t d = c + 1 ; d < cards.size() ; d++){
						for (size_t e = d + 1 ; e < cards.size() ; e++){
							vector<int> candidate;
							candidate.push_back(cards[a]);
							candidate.push_back(cards[b]);
							candidate.push_back(cards[c]);
							candidate.push_back(cards[d]);
							candidate.push_back(cards[e]);

							if (hasRank(candidate, smallestRank) && canPlay(candidate, tableHand, firstPlay)){
								updateBest(best, candidate);
							}
						}
					}
				}
			}
		}

		if (!best.empty()){
			return best;
		}

		for (size_t i = 0 ; i < cards.size() ; i++){
			for (size_t j = i + 1 ; j < cards.size() ; j++){
				vector<int> candidate;
				candidate.push_back(cards[i]);
				candidate.push_back(cards[j]);

				if (hasRank(candidate, smallestRank) && canPlay(candidate, tableHand, firstPlay)){
					updateBest(best, candidate);
				}
			}
		}

		if (!best.empty()){
			return best;
		}

		for (size_t i = 0 ; i < cards.size() ; i++){
			vector<int> candidate;
			candidate.push_back(cards[i]);
			if (getCardRank(cards[i]) == smallestRank && canPlay(candidate, tableHand, firstPlay)){
				return candidate;
			}
		}

		return best;
	}

	int targetCount = tableCardCount(tableHand);

	if (targetCount == 1){
		for (size_t i = 0 ; i < cards.size() ; i++){
			vector<int> candidate;
			candidate.push_back(cards[i]);
			if (canPlay(candidate, tableHand, firstPlay)){
				updateBest(best, candidate);
			}
		}
	}else if (targetCount == 2){
		for (size_t i = 0 ; i < cards.size() ; i++){
			for (size_t j = i + 1 ; j < cards.size() ; j++){
				vector<int> candidate;
				candidate.push_back(cards[i]);
				candidate.push_back(cards[j]);
				if (canPlay(candidate, tableHand, firstPlay)){
					updateBest(best, candidate);
				}
			}
		}
	}else if (targetCount == 5){
		for (size_t a = 0 ; a < cards.size() ; a++){
			for (size_t b = a + 1 ; b < cards.size() ; b++){
				for (size_t c = b + 1 ; c < cards.size() ; c++){
					for (size_t d = c + 1 ; d < cards.size() ; d++){
						for (size_t e = d + 1 ; e < cards.size() ; e++){
							vector<int> candidate;
							candidate.push_back(cards[a]);
							candidate.push_back(cards[b]);
							candidate.push_back(cards[c]);
							candidate.push_back(cards[d]);
							candidate.push_back(cards[e]);
							if (canPlay(candidate, tableHand, firstPlay)){
								updateBest(best, candidate);
							}
						}
					}
				}
			}
		}
	}

	return best;
}
