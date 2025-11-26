#ifndef GAME_ENGINE_H
#define GAME_ENGINE_H

#include <vector>
#include <string>
#include <utility>
#include <iostream>

using namespace std;

// ===== Shared types =====
struct Move { int row; int col; };

// 0 = empty, 1 = Player1, 2 = Player2, -1 = blocked
typedef vector<vector<int>> Board;

// Bot function signature (students only implement this logic)
typedef Move (*BotFn)(const Board& board, int player);

class GameEngine {
public:
    GameEngine(int rows = 7, int cols = 7, bool randomStart = false);

    // Reset to a fresh board
    void reset(bool randomize = false);

    // Access current board (read-only)
    const Board& getBoard() const { return board; }

    // Play one full game; returns winner {1 or 2}
    int playGame(BotFn p1, const string& name1,
                 BotFn p2, const string& name2,
                 bool verbose,
                 vector<Move>& history);

    // Pretty print
    static void printBoard(const Board& b);

    // ===== Static utilities for bots (safe to use in StudentBot) =====
    static pair<int,int> findPiece(const Board& b, int player);
    static vector<Move>  legalMoves(const Board& b, int player);
    static bool          isValidMove(const Board& b, int player, int toRow, int toCol);
    static void          applyMove(Board& b, int player, int toRow, int toCol); // modifies copy

private:
    int  rows, cols;
    bool randomStart;
    Board board;

    Board makeInitialBoard(bool randomize) const;

    // helpers
    static bool inside(const Board& b, int r, int c);
    static bool lineClear(const Board& b, int r1, int c1, int r2, int c2);
};

#endif // GAME_ENGINE_H
