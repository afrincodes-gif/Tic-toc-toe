# Tic-Tac-Toe (C++)

A console-based Tic-Tac-Toe game written in modern C++, with a menu, a scoreboard and an unbeatable computer opponent.

## Features

- **Player vs Player** mode with custom player names
- **Player vs Computer** mode with three difficulty levels:
  - **Easy**: picks random free cells
  - **Medium**: wins when it can, blocks your winning move, otherwise random
  - **Hard**: uses the Minimax algorithm with alpha-beta pruning, so it can never be beaten
- Choose whether you play first (X) or second (O) against the computer
- Scoreboard that tracks wins and draws across rounds
- The starting player alternates every round
- Safe input handling: invalid input never crashes the game
- Clean object-oriented structure (`Board`, `ComputerPlayer`, `Scoreboard`, `Game`)

## Requirements

- A C++ compiler with C++11 support or newer (g++, clang++, MSVC)

## Build and Run

Using `make`:

```bash
make
./tictactoe
```

Or compile manually:

```bash
g++ -std=c++11 -o tictactoe main.cpp
./tictactoe
```

## How to Play

The board is numbered like this:

```
  1 | 2 | 3
 ---+---+---
  4 | 5 | 6
 ---+---+---
  7 | 8 | 9
```

Enter the number of the cell where you want to place your mark. The first player to get three in a row (horizontally, vertically, or diagonally) wins the round. If all cells are filled with no winner, the round is a draw.

## Project Structure

| File | Purpose |
| --- | --- |
| `main.cpp` | Complete game source code |
| `Makefile` | Build script (`make`, `make clean`) |
| `LICENSE` | MIT License |

## License

MIT License. See [LICENSE](LICENSE).
