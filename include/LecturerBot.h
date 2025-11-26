#ifndef LECTURER_BOT_H
#define LECTURER_BOT_H

#include "GameEngine.h"
#include <vector>
#include <string>

using namespace std;

class LecturerBot {
public:
    static Move choose(const Board& board, int player);

private:
    static const int  SEARCH_DEPTH = 3;
    static const int  BEAM_WIDTH   = 6;
    static const int  WIN_SCORE    = 1000000;
    static const int  LOSS_SCORE   = -1000000;
    static const int  W_IMM_MOB    = 10;
    static const int  W_NEXT_MOB   = 4;
    static const int  W_CENTER     = 2;
    static const int  W_SPACING    = 1;
    static const int  BONUS_TRAP_1 = 300;
    static const int  BONUS_TRAP_2 = 120;
    struct NodeCtx {
        int rootPlayer;
        int depthLeft;
        int alpha;
        int beta;
    };
    static int scoreRootMove(const Board& board, int player, const Move& mv);
    static int search(Board& b, int current, NodeCtx ctx);
    static int evaluate(const Board& b, int rootPlayer);
    static int centerPenalty(const Board& b, const Move& rootMv);
    static int spacingBonusAfter(const Board& before, int player, const Move& rootMv);
    static int  immediateMobility(const Board& b, int player);
    static int  bestNextMobilityAfter(Board b, int player);
    static int  opponentMinMobilityAfterMyMove(Board b, int me);
    static int  minOppMobilityAfter(Board b, int opp);


    static int  orderScoreAfter(Board b, int me, const Move& mv);
    static pair<int,int> oppPos(const Board& b, int me);
};

#endif // LECTURER_BOT_H
