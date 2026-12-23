#pragma once

#include <cstdint>
#include <immintrin.h>
#include <string>
#include <vector>

class Notation;

enum Color : uint8_t {
    WHITE,
    BLACK
};
enum Piece : uint8_t {
    PAWN,
    BISHOP,
    KNIGHT,
    ROOK,
    QUEEN,
    KING,
    EMPTY
};
enum Castle : uint8_t {
    WHITE_KING  = 1,
    WHITE_QUEEN = 2,
    BLACK_KING  = 4,
    BLACK_QUEEN = 8
};

struct Move {
    int from = -1;
    int to = -1;
    Piece self = EMPTY;
    Piece promo = EMPTY;
    bool capture = false;
    bool ep = false;
    bool castle = false;

    Move() = default;
    Move(int f, int t, Piece s, bool cap = false, bool e = false, bool c = false, Piece p = EMPTY)
        : from(f), to(t), self(s), promo(p), capture(cap), ep(e), castle(c) {}
    Move(const Move& base, Piece p) : from(base.from), to(base.to), self(base.self), promo(p),
          capture(base.capture), ep(base.ep), castle(base.castle) {}
};

struct Undo {
    Move move{};
    Piece captured = EMPTY;
    int epSquare = -1;
    uint8_t castling = 0;
    uint8_t halfmove = 0;
};


class Board {
private:
    uint64_t pieces[2][6]{};
    Color toMove = WHITE;
    uint8_t castling = 0;
    int epSquare = 64;
    uint8_t halfmove = 0;
    uint16_t fullmove = 1;

    static constexpr const char* pcs = "pbnrqk";
    
    std::vector<Undo> history;

    void putPiece(Color c, Piece t, int sq);
    void removePiece(Color c, Piece t, int sq);

    void slide(int sq, const int* dirs, Piece p, std::vector<Move>& moves, int n) const;
    void generateMoves(int sq, std::vector<Move>& moves) const;

    friend class Notation;
public:
    // Board(); 

    void reset();

    Piece getPiece(Color c, int sq) const;
    bool isEmpty(int sq) const;
    bool isOpp(int sq) const;
    bool isSame(int sq) const;
    bool sqAttacked(int sq) const;
    bool isChecked();
    bool isCheckmate();

    void makeMove(const Move& move);
    void undoMove();
    void legalMoves(int sq, std::vector<Move>& moves);

    int evaluate() const;
    int alphaBeta(int depth, int alpha, int beta, int ply);
    bool bestMove(int depth, Move& best);

    void print() const;
};
