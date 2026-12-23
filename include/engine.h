#pragma once

#include <vector>
class Board;
class Move;

struct MoveScore;

class Engine {
    Board* boardptr;
public:
    Engine(Board& board) : boardptr(&board) {}
    int moveScore(const Move& move) const;
    void generateMoveScores(std::vector<MoveScore>& moveScores) const;
    void pickNext(std::vector<MoveScore>& moves, size_t start) const;
    int evaluate() const;
    int qsearch(int alpha, int beta) const;
    int alphaBeta(int depth, int alpha, int beta);
    bool bestMove(int depth, Move& best);
};