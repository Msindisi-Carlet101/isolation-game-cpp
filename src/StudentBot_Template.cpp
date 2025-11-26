#include "StudentBot_Template.h"
#include <algorithm>
#include <limits>
#include <cmath>
#include <queue>

using namespace std;

// ========== CONFIGURATION CONSTANTS ==========

// Search depths for different game phases
const int EARLY_GAME_DEPTH = 3;  // Fast exploration when board is open
const int MID_GAME_DEPTH = 4;    // Balanced search as board fills
const int LATE_GAME_DEPTH = 5;   // Deeper search for critical endgame
const int BEAM_WIDTH = 12;       // Max number of moves to consider per level

// Terminal state scores
const int WIN_SCORE = 10000000;   // Winning position value
const int LOSS_SCORE = -10000000; // Losing position value

// Evaluation weights (tuned for optimal performance)
const int W_IMM_MOB = 30;      // How much current mobility matters
const int W_NEXT_MOB = 18;     // How much next-turn mobility matters
const int W_OPP_WORST = 15;    // How much opponent's worst case matters
const int W_TERRITORY = 8;     // How much reachable space matters
const int W_FREEDOM = 10;      // How much open position matters
const int W_CENTER = 2;        // How much center control matters
const int W_SPACING = 1;       // How much distance from opponent matters

// Trap bonuses (rewards for limiting opponent's moves)
const int TRAP_BONUS_0 = 8000;  // Opponent has 0 moves (instant win)
const int TRAP_BONUS_1 = 3500;  // Opponent has 1 move (almost trapped)
const int TRAP_BONUS_2 = 1200;  // Opponent has 2 moves (very limited)
const int TRAP_BONUS_3 = 400;   // Opponent has 3 moves (limited)
const int TRAP_BONUS_4 = 150;   // Opponent has 4 moves (somewhat limited)

// ========== UTILITY FUNCTIONS ==========

// Get the opponent's player number
inline int getOpponent(int player) {
    return (player == 1) ? 2 : 1;
}

// Count how many legal moves a player has
inline int countMobility(const Board& b, int player) {
    return (int)GameEngine::legalMoves(b, player).size();
}

// Determine which phase of the game we're in (early/mid/late)
int getGamePhase(const Board& b) {
    // Count how full the board is
    int totalCells = b.size() * b[0].size();
    int occupiedCells = 0;
    for (int i = 0; i < (int)b.size(); i++) {
        for (int j = 0; j < (int)b[0].size(); j++) {
            if (b[i][j] != 0) occupiedCells++;
        }
    }

    // Calculate fill ratio and return phase
    float fillRatio = (float)occupiedCells / totalCells;
    if (fillRatio < 0.3) return 0; // Early game: board mostly empty
    if (fillRatio < 0.6) return 1; // Mid game: board half full
    return 2;                       // Late game: board mostly full
}

// Choose search depth based on game phase and available moves
int getSearchDepth(const Board& b, int totalMoves) {
    int phase = getGamePhase(b);
    if (phase == 0) return EARLY_GAME_DEPTH;  // Search less in open positions
    if (phase == 1) return MID_GAME_DEPTH;    // Balanced search

    // Late game: search deeper when critical (few moves available)
    if (totalMoves < 10) return 6;
    return LATE_GAME_DEPTH;
}

// ========== MOBILITY ANALYSIS FUNCTIONS ==========

// Find the best mobility we can achieve on our next turn
// (Optimistic: assumes we pick the best move)
int bestNextMobility(Board b, int player) {
    vector<Move> moves = GameEngine::legalMoves(b, player);
    if (moves.empty()) return 0;

    // Try each move and find which gives us the most options
    int best = 0;
    for (const Move& mv : moves) {
        Board tmp = b;
        GameEngine::applyMove(tmp, player, mv.row, mv.col);
        int mobility = countMobility(tmp, player);
        if (mobility > best) best = mobility;
    }
    return best;
}

// Find the worst mobility opponent can be forced into
// (Pessimistic for them: their best move still leaves them with this)
int worstOppMobility(Board b, int opp) {
    vector<Move> moves = GameEngine::legalMoves(b, opp);
    if (moves.empty()) return 0;

    // Try each opponent move and find their worst outcome
    int worst = numeric_limits<int>::max();
    for (const Move& mv : moves) {
        Board tmp = b;
        GameEngine::applyMove(tmp, opp, mv.row, mv.col);
        int mobility = countMobility(tmp, opp);
        if (mobility < worst) worst = mobility;
    }
    return (worst == numeric_limits<int>::max()) ? 0 : worst;
}

// ========== SPATIAL ANALYSIS FUNCTIONS ==========

// Count how much empty space is reachable from player's position
// Uses BFS (breadth-first search) with limited depth
int territoryControl(const Board& b, int player, int maxDepth = 4) {
    // Find where the player currently is
    pair<int,int> start = GameEngine::findPiece(b, player);
    if (start.first == -1) return 0;

    int rows = b.size();
    int cols = b[0].size();
    vector<vector<bool>> visited(rows, vector<bool>(cols, false));
    queue<pair<pair<int,int>, int>> q; // Queue of (position, depth)

    // Start BFS from player's position
    q.push({start, 0});
    visited[start.first][start.second] = true;
    int territory = 0;

    // All 8 directions (including diagonals)
    int dirs[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};

    // Explore reachable cells
    while (!q.empty()) {
        auto curr = q.front();
        q.pop();
        int r = curr.first.first;
        int c = curr.first.second;
        int depth = curr.second;

        territory++; // Count this cell

        if (depth >= maxDepth) continue; // Don't explore too far

        // Try all 8 directions
        for (int i = 0; i < 8; i++) {
            int nr = r + dirs[i][0];
            int nc = c + dirs[i][1];
            // Check if valid, unvisited, and empty
            if (nr >= 0 && nr < rows && nc >= 0 && nc < cols &&
                !visited[nr][nc] && b[nr][nc] == 0) {
                visited[nr][nc] = true;
                q.push({{nr, nc}, depth + 1});
            }
        }
    }
    return territory;
}

// Measure how "free" a player's position is
// Combines distance to walls and number of free neighbors
int freedomScore(const Board& b, int player) {
    pair<int,int> pos = GameEngine::findPiece(b, player);
    if (pos.first == -1) return 0;

    int rows = b.size();
    int cols = b[0].size();
    int r = pos.first;
    int c = pos.second;

    // How far from the nearest wall?
    int minDistToBoundary = min({r, rows - 1 - r, c, cols - 1 - c});

    // How many adjacent cells are free?
    int freeNeighbors = 0;
    int dirs[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
    for (int i = 0; i < 8; i++) {
        int nr = r + dirs[i][0];
        int nc = c + dirs[i][1];
        if (nr >= 0 && nr < rows && nc >= 0 && nc < cols && b[nr][nc] == 0) {
            freeNeighbors++;
        }
    }

    // Higher score = more freedom
    return minDistToBoundary + freeNeighbors;
}

// Calculate adaptive center (center of remaining empty space, not fixed center)
// This makes the bot position-independent
int adaptiveCenterScore(const Board& b, int row, int col) {
    // Find the "center of mass" of all empty cells
    int sumR = 0, sumC = 0, count = 0;
    for (int i = 0; i < (int)b.size(); i++) {
        for (int j = 0; j < (int)b[0].size(); j++) {
            if (b[i][j] == 0) { // If cell is empty
                sumR += i;
                sumC += j;
                count++;
            }
        }
    }

    if (count == 0) return 0;

    // Calculate average position of empty cells
    int centerR = sumR / count;
    int centerC = sumC / count;

    // Return negative distance (closer to center = better)
    int dist = abs(row - centerR) + abs(col - centerC);
    return -dist;
}

// ========== EVALUATION FUNCTIONS ==========

// Quick evaluation for fast move ordering
// Used to sort moves so we examine best ones first (better alpha-beta pruning)
int quickEval(const Board& b, int player, const Move& mv) {
    // Simulate the move
    Board tmp = b;
    GameEngine::applyMove(tmp, player, mv.row, mv.col);

    int opp = getOpponent(player);
    int myMoves = countMobility(tmp, player);
    int oppMoves = countMobility(tmp, opp);

    // Favor moves that increase our mobility and decrease theirs
    int score = 20 * (myMoves - oppMoves);
    score += adaptiveCenterScore(tmp, mv.row, mv.col);

    // Big bonuses for moves that trap the opponent
    if (oppMoves == 0) score += 15000;  // Instant win!
    else if (oppMoves == 1) score += 4000;
    else if (oppMoves == 2) score += 1000;
    else if (oppMoves == 3) score += 300;

    return score;
}

// Comprehensive evaluation of a board position
// This is the "brain" that judges how good a position is
int evaluate(const Board& b, int rootPlayer) {
    int opp = getOpponent(rootPlayer);
    int myMoves = countMobility(b, rootPlayer);
    int oppMoves = countMobility(b, opp);

    // Check for terminal states (game over)
    if (oppMoves == 0) return WIN_SCORE;  // We win!
    if (myMoves == 0) return LOSS_SCORE;  // We lose!

    int score = 0;

    // 1. Immediate mobility difference (most important factor)
    score += W_IMM_MOB * (myMoves - oppMoves);

    // 2. Next-turn mobility (planning ahead)
    int myBest = bestNextMobility(b, rootPlayer);
    int oppBest = bestNextMobility(b, opp);
    score += W_NEXT_MOB * (myBest - oppBest);

    // 3. Opponent's worst-case scenario (can we trap them?)
    int oppWorst = worstOppMobility(b, opp);
    score += W_OPP_WORST * (12 - oppWorst); // Reward low opponent worst-case

    // 4. Territory control (who controls more space?)
    int myTerritory = territoryControl(b, rootPlayer, 4);
    int oppTerritory = territoryControl(b, opp, 4);
    score += W_TERRITORY * (myTerritory - oppTerritory);

    // 5. Freedom of movement (who has more room to maneuver?)
    int myFreedom = freedomScore(b, rootPlayer);
    int oppFreedom = freedomScore(b, opp);
    score += W_FREEDOM * (myFreedom - oppFreedom);

    // 6. Trap bonuses (extra rewards for limiting opponent)
    int phase = getGamePhase(b);
    double trapMultiplier = (phase == 2) ? 1.5 : 1.0; // More aggressive in endgame

    if (oppMoves == 0) score += TRAP_BONUS_0 * trapMultiplier;
    else if (oppMoves == 1) score += TRAP_BONUS_1 * trapMultiplier;
    else if (oppMoves == 2) score += TRAP_BONUS_2 * trapMultiplier;
    else if (oppMoves == 3) score += TRAP_BONUS_3 * trapMultiplier;
    else if (oppMoves == 4) score += TRAP_BONUS_4 * trapMultiplier;

    return score;
}

// ========== MINIMAX SEARCH WITH ALPHA-BETA PRUNING ==========

// Recursively search the game tree to find the best move
// Uses alpha-beta pruning to skip bad branches
int minimax(Board& b, int currentPlayer, int rootPlayer, int depth, int alpha, int beta) {
    vector<Move> moves = GameEngine::legalMoves(b, currentPlayer);

    // Terminal: current player has no moves (they lose)
    if (moves.empty()) {
        return (currentPlayer == rootPlayer) ? LOSS_SCORE : WIN_SCORE;
    }

    // Depth limit: evaluate position instead of searching deeper
    if (depth == 0) {
        return evaluate(b, rootPlayer);
    }

    // Order moves by quick evaluation (best moves first for better pruning)
    vector<pair<int, Move>> scored;
    scored.reserve(moves.size());
    for (const Move& mv : moves) {
        int s = quickEval(b, currentPlayer, mv);
        scored.push_back({s, mv});
    }
    sort(scored.begin(), scored.end(),
         [](const pair<int, Move>& a, const pair<int, Move>& b) {
             return a.first > b.first; // Descending order
         });

    // Beam search: only consider top moves (saves time)
    int adaptiveBeam = min(BEAM_WIDTH, max(6, (int)scored.size() / 2));
    int beamLimit = min(adaptiveBeam, (int)scored.size());
    bool isMaximizing = (currentPlayer == rootPlayer);

    if (isMaximizing) {
        // Maximizing player (us): try to get highest score
        int maxEval = numeric_limits<int>::min();
        for (int i = 0; i < beamLimit; i++) {
            Board tmp = b;
            GameEngine::applyMove(tmp, currentPlayer, scored[i].second.row, scored[i].second.col);
            int eval = minimax(tmp, getOpponent(currentPlayer), rootPlayer, depth - 1, alpha, beta);
            maxEval = max(maxEval, eval);
            alpha = max(alpha, eval);
            if (beta <= alpha) break; // Alpha-beta pruning cutoff
        }
        return maxEval;
    } else {
        // Minimizing player (opponent): try to get lowest score
        int minEval = numeric_limits<int>::max();
        for (int i = 0; i < beamLimit; i++) {
            Board tmp = b;
            GameEngine::applyMove(tmp, currentPlayer, scored[i].second.row, scored[i].second.col);
            int eval = minimax(tmp, getOpponent(currentPlayer), rootPlayer, depth - 1, alpha, beta);
            minEval = min(minEval, eval);
            beta = min(beta, eval);
            if (beta <= alpha) break; // Alpha-beta pruning cutoff
        }
        return minEval;
    }
}

// ========== ROOT MOVE EVALUATION ==========

// Score a root-level move (includes root-specific bonuses + deep search)
int scoreRootMove(const Board& board, int player, const Move& mv) {
    // Apply the move
    Board after = board;
    GameEngine::applyMove(after, player, mv.row, mv.col);

    int score = 0;
    int opp = getOpponent(player);

    // Root-level bonuses (position-adaptive)
    score += W_CENTER * adaptiveCenterScore(after, mv.row, mv.col);

    // Spacing bonus (only in early/mid game, not endgame)
    int phase = getGamePhase(board);
    if (phase < 2) {
        pair<int,int> oppPos = GameEngine::findPiece(after, opp);
        if (oppPos.first != -1) {
            int dist = abs(mv.row - oppPos.first) + abs(mv.col - oppPos.second);
            if (dist >= 3 && dist <= 7) score += W_SPACING * dist; // Moderate distance is good
        }
    }

    // Immediate trap detection (how limited is opponent after this move?)
    int oppMob = countMobility(after, opp);
    if (oppMob == 0) score += TRAP_BONUS_0;
    else if (oppMob == 1) score += TRAP_BONUS_1;
    else if (oppMob == 2) score += TRAP_BONUS_2;
    else if (oppMob == 3) score += TRAP_BONUS_3;
    else if (oppMob == 4) score += TRAP_BONUS_4;

    // Deep search: what happens after opponent responds?
    int searchDepth = getSearchDepth(after, oppMob);
    int alpha = numeric_limits<int>::min() / 2;
    int beta = numeric_limits<int>::max() / 2;
    int searchScore = minimax(after, opp, player, searchDepth - 1, alpha, beta);
    score += searchScore;

    return score;
}

// ========== MAIN BOT FUNCTION ==========

// Main entry point: choose the best move for the current position
Move StudentBot_Template(const Board& board, int player) {
    vector<Move> moves = GameEngine::legalMoves(board, player);
    if (moves.empty()) return {0, 0}; // No legal moves (shouldn't happen)

    // Step 1: Quick ordering of all moves
    vector<pair<int, Move>> ordered;
    ordered.reserve(moves.size());
    for (const Move& mv : moves) {
        int s = quickEval(board, player, mv);
        ordered.push_back({s, mv});
    }
    sort(ordered.begin(), ordered.end(),
         [](const pair<int, Move>& a, const pair<int, Move>& b) {
             return a.first > b.first; // Best moves first
         });

    // Step 2: Adaptive candidate limit based on game phase
    int phase = getGamePhase(board);
    int candidateLimit;
    if (phase == 0) candidateLimit = min(15, (int)ordered.size()); // Explore more in early game
    else if (phase == 1) candidateLimit = min(12, (int)ordered.size()); // Balanced in mid game
    else candidateLimit = min(10, (int)ordered.size()); // Focus more in late game

    // Step 3: Evaluate top candidates with full search
    Move bestMove = ordered[0].second;
    int bestScore = numeric_limits<int>::min();

    for (int i = 0; i < candidateLimit; i++) {
        int score = scoreRootMove(board, player, ordered[i].second);
        if (score > bestScore) {
            bestScore = score;
            bestMove = ordered[i].second;
        }
    }

    return bestMove;
}
