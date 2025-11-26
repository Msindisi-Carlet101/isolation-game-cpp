#include "GameEngine.h"
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <iomanip>

using namespace std;

GameEngine::GameEngine(int rows_, int cols_, bool randomStart_)
: rows(rows_), cols(cols_), randomStart(randomStart_) {
    board = makeInitialBoard(randomStart);
}

void GameEngine::reset(bool randomize) {
    board = makeInitialBoard(randomize || randomStart);
}

Board GameEngine::makeInitialBoard(bool randomize) const {
    Board b(rows, vector<int>(cols, 0));

    pair<int,int> p1(0,0), p2(rows-1, cols-1);
    if (randomize) {
        srand((unsigned)time(0));
        p1.first  = rand() % rows; p1.second = rand() % cols;
        do {
            p2.first  = rand() % rows; p2.second = rand() % cols;
        } while (p2 == p1);
    }
    b[p1.first][p1.second] = 1;
    b[p2.first][p2.second] = 2;
    return b;
}

bool GameEngine::inside(const Board& b, int r, int c) {
    return r >= 0 && c >= 0 && r < (int)b.size() && c < (int)b[0].size();
}

pair<int,int> GameEngine::findPiece(const Board& b, int player) {
    for (int r = 0; r < (int)b.size(); r++)
        for (int c = 0; c < (int)b[0].size(); c++)
            if (b[r][c] == player) return make_pair(r,c);
    return make_pair(-1,-1);
}

bool GameEngine::lineClear(const Board& b, int r1, int c1, int r2, int c2) {
    int dr = (r2 == r1) ? 0 : (r2 > r1 ? 1 : -1);
    int dc = (c2 == c1) ? 0 : (c2 > c1 ? 1 : -1);

    // must be straight or diagonal
    bool straight  = (dr == 0 && dc != 0) || (dr != 0 && dc == 0);
    bool diagonal  = (dr != 0 && dc != 0 && abs(r2 - r1) == abs(c2 - c1));
    if (!(straight || diagonal)) return false;

    int r = r1 + dr, c = c1 + dc;
    while (r != r2 || c != c2) {
        if (!inside(b, r, c)) return false;
        if (b[r][c] != 0)     return false;
        r += dr; c += dc;
    }
    return true;
}

bool GameEngine::isValidMove(const Board& b, int player, int toRow, int toCol) {
    pair<int,int> from = findPiece(b, player);
    if (from.first == -1) return false;
    if (!inside(b, toRow, toCol)) return false;
    if (b[toRow][toCol] != 0)     return false;
    return lineClear(b, from.first, from.second, toRow, toCol);
}

vector<Move> GameEngine::legalMoves(const Board& b, int player) {
    vector<Move> moves;
    pair<int,int> from = findPiece(b, player);
    if (from.first == -1) return moves;

    int dirs[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
    for (int i = 0; i < 8; i++) {
        int r = from.first  + dirs[i][0];
        int c = from.second + dirs[i][1];
        while (inside(b, r, c) && b[r][c] == 0) {
            moves.push_back({r,c});
            r += dirs[i][0]; c += dirs[i][1];
        }
    }
    return moves;
}

void GameEngine::applyMove(Board& b, int player, int toRow, int toCol) {
    pair<int,int> from = findPiece(b, player);
    if (from.first == -1) return; // should not happen
    b[from.first][from.second] = -1; // block origin
    b[toRow][toCol] = player;        // move piece
}

static void printRowSep(int cols) {
    for (int i = 0; i < cols; i++) cout << "+---";
    cout << "+\n";
}

void GameEngine::printBoard(const Board& b) {
    int rows = (int)b.size(), cols = (int)b[0].size();
    printRowSep(cols);
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            cout << "|";
            int v = b[r][c];
            if (v == 0) cout << "   ";
            else if (v == -1) cout << " X ";
            else if (v == 1) cout << " P1";
            else if (v == 2) cout << " P2";
        }
        cout << "|\n";
        printRowSep(cols);
    }
}

int GameEngine::playGame(BotFn p1, const string& name1,
                         BotFn p2, const string& name2,
                         bool verbose,
                         vector<Move>& history)
{
    reset(); // fresh board each game
    history.clear();
    int current = 1;
    int maxTurns = rows * cols;

    for (int turn = 0; turn < maxTurns; turn++) {
        if (verbose) {
            cout << "Turn " << (turn+1) << " (" << (current == 1 ? name1 : name2) << ")\n";
            printBoard(board);
        }

        vector<Move> moves = legalMoves(board, current);
        if (moves.empty()) {
            int winner = (current == 1) ? 2 : 1;
            if (verbose) {
                cout << "No legal moves for Player " << current << ". "
                     << "Winner: Player " << winner << " (" << (winner==1?name1:name2) << ")\n";
            }
            return winner;
        }

        Move chosen = (current == 1) ? p1(board, 1) : p2(board, 2);
        if (!isValidMove(board, current, chosen.row, chosen.col)) {
            if (verbose) {
                cout << "Invalid move by Player " << current << ". "
                     << "Winner: Player " << (current==1?2:1) << "\n";
            }
            return (current==1) ? 2 : 1;
        }

        applyMove(board, current, chosen.row, chosen.col);
        history.push_back(chosen);
        current = (current == 1) ? 2 : 1;
    }

    // Should not occur; safety fallback
    if (verbose) cout << "Move limit reached; declaring Player 2 winner by default.\n";
    return 2;
}
