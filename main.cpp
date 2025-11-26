#include <iostream>
#include <vector>
#include <string>
#include <limits>      // for numeric_limits on cin.ignore
#include "GameEngine.h"
#include "Tournament.h"
#include "LecturerBot.h"
#include "StudentBot_Template.h"
// If students add their own bot, include it and add to the registry below:
// #include "StudentBot_1234567.h"

using namespace std;

static void line() { cout << "-----------------------------------------------------\n"; }

int main() {
    // ===== Register all compiled bots here =====
    // Add new student bots to this vector as they’re created.
    vector<Tournament::BotEntry> bots = {
        {"LecturerBot",          &LecturerBot::choose},
        {"StudentBot_Template",  &StudentBot_Template},
        // {"StudentBot_1234567", &StudentBot_1234567},
        // {"StudentBot_2345678", &StudentBot_2345678},
    };

    cout << "Isolation (C++) — Auto Tournament Runner\n";
    line();

    if ((int)bots.size() < 2) {
        cout << "You need at least 2 bots compiled into the project.\n";
        return 0;
    }

    // ===== Minimal settings =====
    int rows = 7, cols = 7;
    cout << "Board rows [enter to keep 7]: ";
    string s; getline(cin, s);
    if (!s.empty()) { try { rows = max(5, min(12, stoi(s))); } catch (...) { rows = 7; } }

    cout << "Board cols [enter to keep 7]: ";
    getline(cin, s);
    if (!s.empty()) { try { cols = max(5, min(12, stoi(s))); } catch (...) { cols = 7; } }

    bool randomStart = false;
    cout << "Random starting positions? (y/n, default n): ";
    getline(cin, s);
    if (!s.empty() && (s[0]=='y' || s[0]=='Y')) randomStart = true;

    bool verbose = false;
    cout << "Verbose per-move board print? (y/n, default n): ";
    getline(cin, s);
    if (!s.empty() && (s[0]=='y' || s[0]=='Y')) verbose = true;

    int rounds = 5;
    cout << "Rounds per pairing (default 5): ";
    getline(cin, s);
    if (!s.empty()) { try { rounds = max(1, stoi(s)); } catch (...) { rounds = 5; } }

    // Build the tournament with chosen settings
    Tournament tour(rows, cols, randomStart, verbose);

    // Show who’s in
    cout << "\nRegistered Bots:\n";
    for (int i = 0; i < (int)bots.size(); i++) {
        cout << "  [" << i << "] " << bots[i].name << "\n";
    }
    line();

    // ===== 1) Full round-robin among ALL bots =====
    vector<int> allIdx;
    for (int i = 0; i < (int)bots.size(); i++) allIdx.push_back(i);

    cout << "Running FULL ROUND-ROBIN among all bots (" << rounds << " rounds per pairing)...\n\n";
    tour.runRoundRobin(bots, allIdx, rounds);

    // ===== 2) Each student bot vs LecturerBot (Head-to-Head) =====
    // Find index of LecturerBot; treat all others as students
    int lecIdx = -1;
    for (int i = 0; i < (int)bots.size(); i++) {
        if (bots[i].name == "LecturerBot") { lecIdx = i; break; }
    }
    if (lecIdx != -1) {
        cout << "Running HEAD-TO-HEAD vs LecturerBot (" << rounds << " rounds each)...\n\n";
        for (int i = 0; i < (int)bots.size(); i++) {
            if (i == lecIdx) continue; // skip Lecturer vs Lecturer
            cout << "Match-Up: " << bots[i].name << " vs LecturerBot\n";
            tour.runHeadToHead(bots, i, lecIdx, rounds);
        }
    } else {
        cout << "Warning: LecturerBot not found in registry, skipping head-to-head tests.\n";
    }

    cout << "All scheduled tournaments complete. Goodbye!\n";
    return 0;
}
