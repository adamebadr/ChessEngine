#include "engine.h"
#include "board.h"
#include <algorithm>
#include <fstream>

int Engine::moveScore(const Move &move) const {
    static const int val[6] = {100, 330, 320, 500, 900, 0};
    int score = 0;
    if (move.capture) {
        Piece captured = board.getPiece((board.current() == WHITE) ? BLACK : WHITE, move.to);
        if (captured == EMPTY) { captured = PAWN; }
        score += 10000 + val[captured] * 10 - val[move.self];
    }
    if (move.promo != EMPTY) { score += 9000 + val[move.promo]; }
    return score;
}

void Engine::generateMoveScores(std::vector<MoveScore> &moveScores) {
    std::vector<Move> rawMoves;
    for (uint64_t bb = board.occupied(board.current()); bb; bb &= bb - 1) {
        board.legalMoves(__builtin_ctzll(bb), rawMoves);
    }

    moveScores.reserve(rawMoves.size());
    for (Move &move : rawMoves) { moveScores.push_back(MoveScore{move, moveScore(move)}); }
}

void Engine::pickNext(std::vector<MoveScore> &moves, size_t start) const {
    size_t best = start;
    for (size_t j = start + 1; j < moves.size(); j++) {
        if (moves[j].score > moves[best].score) { best = j; }
    }
    if (best != start) { std::swap(moves[start], moves[best]); }
}
int Engine::evaluate() const { // TODO: Evaluation by position to be improved later
    // clang-format off
    int pst[6][64] = {
        // PAWN
        {
            0,   0,   0,   0,   0,   0,   0,   0,
            2,   4,   4,  -6,  -6,   4,   4,   2,
            -4,  -2,   0,   4,   4,   0,  -2,  -4,
            -6,  -2,   4,   8,   8,   4,  -2,  -6,
            -6,  -2,   4,  16,  16,   4,  -2,  -6,
            -4,  -2,   8,  12,  12,   8,  -2,  -4,
            2,   4,   4, -12, -12,   4,   4,   2,
            0,   0,   0,   0,   0,   0,   0,   0
        },
        // BISHOP
        {
            -14,  -6,  -6,  -6,  -6,  -6,  -6, -14,
            -6,   2,   2,   2,   2,   2,   2,  -6,
            -6,   2,   6,   8,   8,   6,   2,  -6,
            -6,   4,   8,  12,  12,   8,   4,  -6,
            -6,   2,   8,  12,  12,   8,   2,  -6,
            -6,   6,   6,   8,   8,   6,   6,  -6,
            -6,  10,   2,   2,   2,   2,  10,  -6,
            -14, -14,  -6,  -6,  -6,  -6, -14, -14
        },
        // KNIGHT
        {
            -44, -28, -20, -16, -16, -20, -28, -44,
            -28, -12,  -4,   0,   0,  -4, -12, -28,
            -20,  -4,   8,  12,  12,   8,  -4, -20,
            -16,   0,  12,  20,  20,  12,   0, -16,
            -16,   0,  12,  20,  20,  12,   0, -16,
            -20,  -4,   8,  12,  12,   8,  -4, -20,
            -28, -12,  -4,   0,   0,  -4, -12, -28,
            -44, -28, -20, -16, -16, -20, -28, -44
        },
        // ROOK
        {
            4,   8,   8,  12,  12,   8,   8,   4,
            8,  12,  12,  16,  16,  12,  12,   8,
            -4,   0,   0,   4,   4,   0,   0,  -4,
            -12,  -8,  -8,  -4,  -4,  -8,  -8, -12,
            -16, -12, -12,  -8,  -8, -12, -12, -16,
            -20, -16, -16, -12, -12, -16, -16, -20,
            -24, -20, -20, -16, -16, -20, -20, -24,
            0,   4,   4,   8,   8,   4,   4,   0
        },
        // QUEEN
        {
            -4,   0,   0,   2,   2,   0,   0,  -4,
            -2,   2,   4,   4,   4,   4,   2,  -2,
            -2,   2,   4,   6,   6,   4,   2,  -2,
            -2,   4,   6,   6,   6,   6,   4,  -2,
            -4,   2,   6,   6,   6,   6,   2,  -4,
            -4,   0,   4,   4,   4,   4,   0,  -4,
            -6,  -2,   0,   2,   2,   0,  -2,  -6,
            -6,  -4,  -4,  -4,  -4,  -4,  -4,  -6
        },
        // KING
        {
            -60, -50, -50, -50, -50, -50, -50, -60,
            -50, -40, -40, -40, -40, -40, -40, -50,
            -40, -30, -30, -30, -30, -30, -30, -40,
            -30, -20, -20, -20, -20, -20, -20, -30,
            -20, -10, -10, -10, -10, -10, -10, -20,
            -10,   0,   0,   0,   0,   0,   0, -10,
            0,  16,  12,   0,   0,  12,  16,   0,
            0,  16,  16, -10, -10,  16,  16,   0
        }
    };
    // clang-format on
    static const int val[6] = {100, 330, 320, 500, 900, 0};
    int score = 0;

    for (int t = 0; t < 6; t++) {
        uint64_t w = board.pieceBB(WHITE, static_cast<Piece>(t));
        while (w) {
            int sq = __builtin_ctzll(w);
            score += val[t];
            score += pst[t][sq ^ 56];
            w &= w - 1;
        }

        uint64_t b = board.pieceBB(BLACK, static_cast<Piece>(t));
        while (b) {
            int sq = __builtin_ctzll(b);
            score -= val[t];
            score -= pst[t][sq];
            b &= b - 1;
        }
    }
    return score;
}

int Engine::qsearch(int alpha, int beta) {
    int eval = evaluate();
    eval = (board.current() == WHITE) ? eval : -eval;

    if (eval >= beta) { return beta; }
    if (eval > alpha) { alpha = eval; }

    std::vector<MoveScore> moves;
    generateMoveScores(moves);
    for (size_t i = 0; i < moves.size(); i++) {
        pickNext(moves, i);
        const Move &move = moves[i].move;
        if (!move.capture && move.promo == EMPTY) { continue; }

        board.makeMove(move);
        int score = -qsearch(-beta, -alpha);
        board.undoMove();
        if (score >= beta) { return beta; }
        if (score > alpha) { alpha = score; }
    }
    return alpha;
}

int Engine::alphaBeta(int depth, int alpha, int beta) {
    if (depth == 0) {
        // int score = evaluate();
        // return board.current() == WHITE ? score : -score;
        return qsearch(alpha, beta);
    }

    uint64_t key = board.hashKey();
    TTEntry &entry = tt[key & (tt.size() - 1)];
    Move ttMove;
    if (entry.key == key) {
        ttMove = entry.best;
        if (entry.depth >= depth) {
            if (entry.bound == EXACT) { return entry.score; }
            if (entry.bound == LOWER && entry.score >= beta) { return beta; }
            if (entry.bound == UPPER && entry.score <= alpha) { return alpha; }
        }
    }

    std::vector<MoveScore> moves;
    generateMoveScores(moves);

    if (moves.empty()) { return board.isChecked() ? -100000 - depth : 0; }

    for (auto &ms : moves) {
        if (ms.move.from == ttMove.from && ms.move.to == ttMove.to &&
                ms.move.promo == ttMove.promo) {
            ms.score = 1000000;
        }
    }

    int alphaO = alpha;
    Move best;
    for (size_t i = 0; i < moves.size(); i++) {
        pickNext(moves, i);
        const Move &move = moves[i].move;
        board.makeMove(move);
        int score = -alphaBeta(depth - 1, -beta, -alpha);
        board.undoMove();
        if (score >= beta) {
            entry = {key, beta, depth, LOWER, move};
            return beta;
        }
        if (score > alpha) {
            alpha = score;
            best = move;
        }
    }
    entry = {key, alpha, depth, alpha > alphaO ? EXACT : UPPER, best};
    return alpha;
}

bool Engine::bestMove(int depth, Move &best) {
    std::vector<MoveScore> moves;
    generateMoveScores(moves);

    if (moves.empty()) { return false; }

    for (auto &ms : moves) {
        if (ms.move.from == best.from && ms.move.to == best.to && ms.move.promo == best.promo) {
            ms.score = 1000000;
        }
    }

    int alpha = -1000000;
    for (size_t i = 0; i < moves.size(); ++i) {
        pickNext(moves, i);
        const Move &m = moves[i].move;

        board.makeMove(m);
        int score = -alphaBeta(depth - 1, -1000000, -alpha);
        board.undoMove();

        if (score > alpha) {
            alpha = score;
            best = m;
        }
    }

    return true;
}

void Engine::saveTT(const std::string &path) const {
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char *>(tt.data()), tt.size() * sizeof(TTEntry));
}

void Engine::loadTT(const std::string &path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) { return; }
    in.read(reinterpret_cast<char *>(tt.data()), tt.size() * sizeof(TTEntry));
}
