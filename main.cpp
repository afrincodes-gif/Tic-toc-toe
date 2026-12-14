/*
 * Tic-Tac-Toe in C++
 *
 * Features:
 *   - Player vs Player
 *   - Player vs Computer (Easy / Medium / Hard)
 *   - Hard mode uses the Minimax algorithm with alpha-beta pruning,
 *     so the computer can never be beaten
 *   - Scoreboard that tracks wins and draws across rounds
 *   - Starting player alternates every round
 *   - Safe input handling (bad input never crashes the game)
 *
 * Build:  g++ -std=c++11 -o tictactoe main.cpp
 */

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <vector>

using namespace std;

// ===================================================================
//  Constants and enums
// ===================================================================

const char EMPTY  = ' ';
const char MARK_X = 'X';
const char MARK_O = 'O';

enum class Mode { PVP, PVC };
enum class Difficulty { EASY, MEDIUM, HARD };

char otherMark(char mark) {
    return mark == MARK_X ? MARK_O : MARK_X;
}

string difficultyName(Difficulty d) {
    switch (d) {
        case Difficulty::EASY:   return "Easy";
        case Difficulty::MEDIUM: return "Medium";
        default:                 return "Hard";
    }
}

// ===================================================================
//  Utility helpers (input, random numbers)
// ===================================================================

namespace util {

    // Called when the input stream is closed (Ctrl+D / end of piped input).
    void quitOnEof() {
        cout << "\n  Input closed. Goodbye!\n";
        exit(0);
    }

    // Throw away whatever is left on the current input line.
    void clearLine() {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }

    // Read a whole line of text after showing a prompt.
    string readLine(const string& prompt) {
        cout << prompt;
        string text;
        if (!getline(cin, text)) quitOnEof();
        return text;
    }

    // Keep asking until the user enters an integer in [lo, hi].
    int readInt(const string& prompt, int lo, int hi) {
        while (true) {
            cout << prompt;
            int value;
            if (cin >> value) {
                clearLine();
                if (value >= lo && value <= hi) return value;
            } else {
                if (cin.eof()) quitOnEof();
                clearLine();
            }
            cout << "  Invalid input! Enter a number from "
                 << lo << " to " << hi << ".\n";
        }
    }

    // Read a player name; use the fallback if the user just presses Enter.
    string readName(const string& prompt, const string& fallback) {
        string name = readLine(prompt);
        if (name.empty()) return fallback;
        if (name.size() > 15) name.resize(15);
        return name;
    }

    // Ask a yes/no question.
    bool askYesNo(const string& prompt) {
        while (true) {
            string answer = readLine(prompt + " (y/n): ");
            if (!answer.empty()) {
                char c = static_cast<char>(tolower(static_cast<unsigned char>(answer[0])));
                if (c == 'y') return true;
                if (c == 'n') return false;
            }
            cout << "  Please type y or n.\n";
        }
    }

    // Random integer in [lo, hi].
    int randomInt(int lo, int hi) {
        static mt19937 rng(random_device{}());
        uniform_int_distribution<int> dist(lo, hi);
        return dist(rng);
    }

}  // namespace util

// ===================================================================
//  Board: stores the 3x3 grid and knows the rules of the game
// ===================================================================

class Board {
public:
    Board() { reset(); }

    void reset() { cells.fill(EMPTY); }

    bool isValidMove(int pos) const {
        return pos >= 0 && pos < 9 && cells[pos] == EMPTY;
    }

    bool place(int pos, char mark) {
        if (!isValidMove(pos)) return false;
        cells[pos] = mark;
        return true;
    }

    void undo(int pos) { cells[pos] = EMPTY; }

    vector<int> availableMoves() const {
        vector<int> moves;
        for (int i = 0; i < 9; i++)
            if (cells[i] == EMPTY) moves.push_back(i);
        return moves;
    }

    bool isFull() const { return availableMoves().empty(); }

    bool hasWon(char mark) const {
        static const int lines[8][3] = {
            {0, 1, 2}, {3, 4, 5}, {6, 7, 8},   // rows
            {0, 3, 6}, {1, 4, 7}, {2, 5, 8},   // columns
            {0, 4, 8}, {2, 4, 6}               // diagonals
        };
        for (const auto& line : lines) {
            if (cells[line[0]] == mark &&
                cells[line[1]] == mark &&
                cells[line[2]] == mark)
                return true;
        }
        return false;
    }

    // Empty cells show their number so the player knows what to type.
    void display() const {
        cout << "\n";
        for (int row = 0; row < 3; row++) {
            cout << "     ";
            for (int col = 0; col < 3; col++) {
                int idx = row * 3 + col;
                char shown = (cells[idx] == EMPTY) ? static_cast<char>('1' + idx)
                                                   : cells[idx];
                cout << " " << shown << " ";
                if (col < 2) cout << "|";
            }
            cout << "\n";
            if (row < 2) cout << "     ---+---+---\n";
        }
        cout << "\n";
    }

private:
    array<char, 9> cells;
};

// ===================================================================
//  ComputerPlayer: three levels of artificial intelligence
// ===================================================================

class ComputerPlayer {
public:
    ComputerPlayer() : mark(MARK_O), difficulty(Difficulty::EASY) {}
    ComputerPlayer(char m, Difficulty d) : mark(m), difficulty(d) {}

    int chooseMove(Board& board) const {
        switch (difficulty) {
            case Difficulty::EASY:   return randomMove(board);
            case Difficulty::MEDIUM: return mediumMove(board);
            default:                 return bestMove(board);
        }
    }

private:
    char mark;
    Difficulty difficulty;

    // Easy: pick any free cell.
    int randomMove(const Board& board) const {
        vector<int> moves = board.availableMoves();
        return moves[util::randomInt(0, static_cast<int>(moves.size()) - 1)];
    }

    // Does placing 'who' on some free cell win immediately? Return that cell.
    int findWinningMove(Board& board, char who) const {
        for (int move : board.availableMoves()) {
            board.place(move, who);
            bool wins = board.hasWon(who);
            board.undo(move);
            if (wins) return move;
        }
        return -1;
    }

    // Medium: win if possible, block the opponent if needed, else random.
    int mediumMove(Board& board) const {
        int move = findWinningMove(board, mark);
        if (move != -1) return move;
        move = findWinningMove(board, otherMark(mark));
        if (move != -1) return move;
        return randomMove(board);
    }

    // Minimax with alpha-beta pruning. Positive score = good for the computer.
    int minimax(Board& board, bool maximizing, int depth, int alpha, int beta) const {
        if (board.hasWon(mark))            return 10 - depth;
        if (board.hasWon(otherMark(mark))) return depth - 10;
        if (board.isFull())                return 0;

        if (maximizing) {
            int best = -1000;
            for (int move : board.availableMoves()) {
                board.place(move, mark);
                best = max(best, minimax(board, false, depth + 1, alpha, beta));
                board.undo(move);
                alpha = max(alpha, best);
                if (beta <= alpha) break;
            }
            return best;
        } else {
            int best = 1000;
            for (int move : board.availableMoves()) {
                board.place(move, otherMark(mark));
                best = min(best, minimax(board, true, depth + 1, alpha, beta));
                board.undo(move);
                beta = min(beta, best);
                if (beta <= alpha) break;
            }
            return best;
        }
    }

    // Hard: try every move, keep the best ones, pick randomly among ties.
    int bestMove(Board& board) const {
        int bestScore = -1000;
        vector<int> bestMoves;
        for (int move : board.availableMoves()) {
            board.place(move, mark);
            int score = minimax(board, false, 1, -1000, 1000);
            board.undo(move);
            if (score > bestScore) {
                bestScore = score;
                bestMoves.clear();
                bestMoves.push_back(move);
            } else if (score == bestScore) {
                bestMoves.push_back(move);
            }
        }
        return bestMoves[util::randomInt(0, static_cast<int>(bestMoves.size()) - 1)];
    }
};

// ===================================================================
//  Scoreboard: keeps track of results during a session
// ===================================================================

struct Scoreboard {
    int xWins = 0;
    int oWins = 0;
    int draws = 0;

    void record(char winner) {
        if (winner == MARK_X)      xWins++;
        else if (winner == MARK_O) oWins++;
        else                       draws++;
    }

    int totalGames() const { return xWins + oWins + draws; }

    void show(const string& nameX, const string& nameO) const {
        cout << "  ==============  SCOREBOARD  ==============\n";
        cout << "  " << left << setw(18) << (nameX + " (X)") << ": " << xWins << "\n";
        cout << "  " << left << setw(18) << (nameO + " (O)") << ": " << oWins << "\n";
        cout << "  " << left << setw(18) << "Draws"            << ": " << draws << "\n";
        cout << "  " << left << setw(18) << "Rounds played"    << ": " << totalGames() << "\n";
        cout << "  ==========================================\n\n";
    }
};

// ===================================================================
//  Game: menus, setup and the main game loop
// ===================================================================

class Game {
public:
    Game() : mode(Mode::PVP), nameX("Player X"), nameO("Player O"), cpuMark(MARK_O) {}

    void run() {
        printBanner();
        bool running = true;
        while (running) {
            printMenu();
            int choice = util::readInt("  Your choice: ", 1, 5);
            switch (choice) {
                case 1: setupPvP(); playSession();             break;
                case 2: setupPvC(); playSession();             break;
                case 3: score.show(nameX, nameO);              break;
                case 4: printRules();                          break;
                case 5: running = false;                       break;
            }
        }
        cout << "\n  Thanks for playing Tic-Tac-Toe. Goodbye!\n\n";
    }

private:
    Board board;
    Scoreboard score;
    Mode mode;
    string nameX;
    string nameO;
    char cpuMark;
    ComputerPlayer cpu;

    // ---------------------------- screens ----------------------------

    void printBanner() const {
        cout << "\n";
        cout << "  ========================================\n";
        cout << "  |           TIC  -  TAC  -  TOE        |\n";
        cout << "  ========================================\n";
    }

    void printMenu() const {
        cout << "\n  MAIN MENU\n";
        cout << "  1) Player vs Player\n";
        cout << "  2) Player vs Computer\n";
        cout << "  3) Show last scoreboard\n";
        cout << "  4) How to play\n";
        cout << "  5) Exit\n\n";
    }

    void printRules() const {
        cout << "\n  HOW TO PLAY\n";
        cout << "  - The board has 9 cells, numbered 1 to 9:\n";
        cout << "\n";
        cout << "         1 | 2 | 3\n";
        cout << "        ---+---+---\n";
        cout << "         4 | 5 | 6\n";
        cout << "        ---+---+---\n";
        cout << "         7 | 8 | 9\n";
        cout << "\n";
        cout << "  - Players take turns typing the number of a free cell.\n";
        cout << "  - Get three of your marks in a row (horizontal, vertical\n";
        cout << "    or diagonal) to win the round.\n";
        cout << "  - If the board fills up with no winner, it is a draw.\n";
        cout << "  - The player who starts changes every round.\n";
    }

    // ---------------------------- setup ----------------------------

    void setupPvP() {
        mode = Mode::PVP;
        nameX = util::readName("\n  Name of player 1 (X): ", "Player X");
        nameO = util::readName("  Name of player 2 (O): ", "Player O");
        score = Scoreboard();
    }

    void setupPvC() {
        mode = Mode::PVC;
        string human = util::readName("\n  Your name (press Enter for 'You'): ", "You");

        cout << "\n  Difficulty:\n";
        cout << "    1) Easy\n";
        cout << "    2) Medium\n";
        cout << "    3) Hard (unbeatable)\n";
        int level = util::readInt("  Choose difficulty: ", 1, 3);
        Difficulty diff = (level == 1) ? Difficulty::EASY
                        : (level == 2) ? Difficulty::MEDIUM
                                       : Difficulty::HARD;

        bool humanIsX = util::askYesNo("  Do you want to be X (goes first)?");
        cpuMark = humanIsX ? MARK_O : MARK_X;
        cpu = ComputerPlayer(cpuMark, diff);

        nameX = humanIsX ? human : "Computer";
        nameO = humanIsX ? "Computer" : human;
        score = Scoreboard();

        cout << "\n  You are playing against the computer ("
             << difficultyName(diff) << ").\n";
    }

    // ---------------------------- gameplay ----------------------------

    const string& nameFor(char mark) const {
        return mark == MARK_X ? nameX : nameO;
    }

    bool isComputer(char mark) const {
        return mode == Mode::PVC && mark == cpuMark;
    }

    int humanTurn(char mark) {
        while (true) {
            string prompt = "  " + nameFor(mark) + " (" + mark + "), choose a cell (1-9): ";
            int pos = util::readInt(prompt, 1, 9) - 1;
            if (board.isValidMove(pos)) return pos;
            cout << "  That cell is already taken. Try another one.\n";
        }
    }

    int computerTurn() {
        cout << "  Computer is thinking...\n";
        return cpu.chooseMove(board);
    }

    void playRound(char starter) {
        board.reset();
        char current = starter;
        cout << "\n  --- New round: " << nameFor(starter) << " starts ---\n";

        while (true) {
            board.display();
            int move = isComputer(current) ? computerTurn() : humanTurn(current);
            board.place(move, current);

            if (board.hasWon(current)) {
                board.display();
                cout << "  " << nameFor(current) << " (" << current << ") wins this round!\n\n";
                score.record(current);
                return;
            }
            if (board.isFull()) {
                board.display();
                cout << "  It's a draw!\n\n";
                score.record(EMPTY);
                return;
            }
            current = otherMark(current);
        }
    }

    void playSession() {
        char starter = MARK_X;
        do {
            playRound(starter);
            score.show(nameX, nameO);
            starter = otherMark(starter);
        } while (util::askYesNo("  Play another round?"));
    }
};

// ===================================================================
//  Entry point
// ===================================================================

int main() {
    Game game;
    game.run();
    return 0;
}
