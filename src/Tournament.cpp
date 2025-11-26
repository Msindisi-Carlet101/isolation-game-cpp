#include "Tournament.h"
#include <iostream>
#include <iomanip>
#include <algorithm>

using namespace std;

Tournament::Tournament(int rows_, int cols_, bool randomStart_, bool verbose_)
: rows(rows_), cols(cols_), randomStart(randomStart_), verbose(verbose_) {}

void Tournament::printRanking(const vector<BotEntry>& players, const vector<int>& order, const vector<Stats>& stats) {
    struct Row { string name; int wins; int losses; double pct; int orig; };
    vector<Row> table;
    for (int k = 0; k < (int)order.size(); k++) {
        int idx = order[k];
        int w = stats[idx].wins, l = stats[idx].losses;
        double pct = (w + l) ? (100.0 * w) / (w + l) : 0.0;
        table.push_back({players[idx].name, w, l, pct, idx});
    }
    sort(table.begin(), table.end(), [](const Row& a, const Row& b){
        if (a.pct != b.pct) return a.pct > b.pct;
        return a.wins > b.wins;
    });

    cout << "ISOLATION TOURNAMENT RANKINGS\n";
    cout << "=============================\n";
    cout << left << setw(4) << "Rank" << setw(24) << "Player"
         << right << setw(7) << "Win%" << setw(8) << "Wins" << setw(9) << "Losses" << "\n";
    cout << "---------------------------------------------------\n";
    for (int r = 0; r < (int)table.size(); r++) {
        cout << left << setw(4) << (r+1)
             << setw(24) << table[r].name
             << right << setw(7) << fixed << setprecision(1) << table[r].pct
             << setw(8) << table[r].wins
             << setw(9) << table[r].losses << "\n";
    }
    cout << "\n";
}

void Tournament::runHeadToHead(const vector<BotEntry>& players, int idxA, int idxB, int rounds) {
    if (idxA < 0 || idxA >= (int)players.size() || idxB < 0 || idxB >= (int)players.size() || idxA == idxB) {
        cout << "Invalid indices for Head-to-Head.\n"; return;
    }
    vector<Stats> stats(players.size());
    GameEngine engine(rows, cols, randomStart);

    for (int r = 0; r < rounds; r++) {
        bool swapOrder = (r % 2 == 1);
        int A = swapOrder ? idxB : idxA;
        int B = swapOrder ? idxA : idxB;

        vector<Move> history;
        int winner = engine.playGame(players[A].fn, players[A].name,
                                     players[B].fn, players[B].name,
                                     verbose, history);
        if (winner == 1) { stats[A].wins++; stats[B].losses++; }
        else             { stats[B].wins++; stats[A].losses++; }
    }
    vector<int> order = {idxA, idxB};
    printRanking(players, order, stats);
}

void Tournament::runRoundRobin(const vector<BotEntry>& players, const vector<int>& indices, int rounds) {
    if ((int)indices.size() < 2) { cout << "Need at least 2 players.\n"; return; }
    vector<Stats> stats(players.size());
    GameEngine engine(rows, cols, randomStart);

    for (int a = 0; a < (int)indices.size(); a++) {
        for (int b = a + 1; b < (int)indices.size(); b++) {
            int idxA = indices[a], idxB = indices[b];
            for (int r = 0; r < rounds; r++) {
                bool swapOrder = (r % 2 == 1);
                int A = swapOrder ? idxB : idxA;
                int B = swapOrder ? idxA : idxB;

                vector<Move> history;
                int winner = engine.playGame(players[A].fn, players[A].name,
                                             players[B].fn, players[B].name,
                                             verbose, history);
                if (winner == 1) { stats[A].wins++; stats[B].losses++; }
                else             { stats[B].wins++; stats[A].losses++; }
            }
        }
    }
    printRanking(players, indices, stats);
}
