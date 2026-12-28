#pragma once

#include "board.h"
#include <cstdint>
#include <vector>

struct MoveScore {
    Move move;
    int score;
};

enum Bound : uint8_t { EXACT, LOWER, UPPER };
struct TTEntry {
    uint64_t key = 0;
    int score = 0;
    int depth = -1;
    Bound bound = EXACT;
    Move best;
};

class Engine {
private:
    Board &board;
    std::vector<TTEntry> tt = std::vector<TTEntry>(1 << 20);

public:
    Engine(Board &brd) : board(brd) {}
    int moveScore(const Move &move) const;
    void generateMoveScores(std::vector<MoveScore> &moveScores);
    void pickNext(std::vector<MoveScore> &moves, size_t start) const;
    int evaluate() const;
    int qsearch(int alpha, int beta);
    int alphaBeta(int depth, int alpha, int beta);
    bool bestMove(int depth, Move &best);

    void saveTT(const std::string &path) const;
    void loadTT(const std::string &path);
};
