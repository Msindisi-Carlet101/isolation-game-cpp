#ifndef TOURNAMENT_H
#define TOURNAMENT_H

#include <vector>
#include <string>
#include "GameEngine.h"

using namespace std;

class Tournament {
public:
    struct BotEntry {
        string name;
        BotFn   fn;
    };

    Tournament(int rows = 7, int cols = 7, bool randomStart = false, bool verbose = false);

    void setBoard(int rows, int cols) { this->rows = rows; this->cols = cols; }
    void setRandomStart(bool rs)      { randomStart = rs; }
    void setVerbose(bool v)           { verbose = v; }

    // Modes
    void runHeadToHead(const vector<BotEntry>& players, int idxA, int idxB, int rounds);
    void runRoundRobin(const vector<BotEntry>& players, const vector<int>& indices, int rounds);

private:
    int rows, cols;
    bool randomStart;
    bool verbose;

    struct Stats { int wins = 0; int losses = 0; };

    void printRanking(const vector<BotEntry>& players, const vector<int>& order, const vector<Stats>& stats);
};

#endif // TOURNAMENT_H
