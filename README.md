# 🎮 Isolation Game Bot: Adaptive Minimax AI

[![C++](https://img.shields.io/badge/C++-17-blue.svg)](https://en.cppreference.com/w/cpp/17)
[![Win Rate](https://img.shields.io/badge/Win%20Rate-92%25-success.svg)](https://github.com/Msindisi-Carlet101/isolation-game-cpp)
[![License](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

> An intelligent AI bot for the Isolation board game that achieves **92% win rate** with random positions and **100% with fixed positions** through adaptive minimax search and position-independent evaluation.

## 📋 Table of Contents
- [About the Game](#about-the-game)
- [Key Features](#key-features)
- [Algorithm Overview](#algorithm-overview)
- [Performance](#performance)
- [Installation & Usage](#installation--usage)
- [Project Structure](#project-structure)
- [Technical Details](#technical-details)
- [Future Improvements](#future-improvements)
- [Author](#author)

## 🎯 About the Game

**Isolation** is a two-player adversarial board game played on a 7×7 grid where:
- Players move like chess queens (any number of squares horizontally, vertically, or diagonally)
- After each move, the departed square becomes **permanently blocked**
- The first player unable to move **loses**
- Perfect information, deterministic, zero-sum game

### Strategic Elements
- ✅ Maximize personal mobility
- ❌ Restrict opponent movement
- 🎯 Control center territory early
- 🪤 Execute traps near edges late

## ⭐ Key Features

### 🧠 Position-Independent Intelligence
Unlike traditional approaches that rely on fixed board geometry, this bot:
- Calculates **center of mass** of empty spaces dynamically
- Adapts strategy regardless of starting positions
- Achieves consistent performance across diverse game states

### 🔍 Multi-Layered Mobility Analysis
Three-level evaluation system:
1. **Immediate Mobility** (weight: 30) - Current move count differential
2. **Next-Turn Optimistic** (weight: 18) - Best-case future mobility
3. **Opponent Worst-Case** (weight: 15) - Minimum opponent mobility (trap detection)

### 📊 Adaptive Search Depth
Dynamic depth adjustment based on game phase:
- **Early Game** (0-30% full): Depth 3, explore 15 candidates
- **Mid Game** (30-60% full): Depth 4, evaluate 12 candidates  
- **Late Game** (60-100% full): Depth 5-6, focus on 10 candidates with 1.5× trap bonuses

### ⚡ Performance Optimizations
- **Alpha-Beta Pruning**: Up to 75% node reduction
- **Beam Search**: Limit to 12 best moves per level
- **BFS Territory Control**: Depth-4 spatial awareness

## 📈 Performance

| Configuration | Win Rate | Games Played |
|--------------|----------|--------------|
| **Random Positions** | 92% | 125 (25 rounds × 5 games) |
| **Fixed Positions** | 100% | 125 (25 rounds × 5 games) |

### Trap Detection Bonuses
