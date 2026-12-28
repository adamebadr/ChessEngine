#pragma once

#include "notation.h"
#include <cstdint>
#include <vector>

enum Color : uint8_t { WHITE, BLACK };
enum Piece : uint8_t { PAWN, BISHOP, KNIGHT, ROOK, QUEEN, KING, EMPTY };
enum Castle : uint8_t { WHITE_KING = 1, WHITE_QUEEN = 2, BLACK_KING = 4, BLACK_QUEEN = 8 };

struct Move {
    uint8_t from = -1;
    uint8_t to = -1;
    Piece self = EMPTY;
    Piece promo = EMPTY;
    bool capture = false;
    bool ep = false;
    bool castle = false;

    Move() = default;
    Move(uint8_t f, uint8_t t, Piece s, bool cap = false, bool e = false, bool c = false,
            Piece p = EMPTY)
        : from(f), to(t), self(s), promo(p), capture(cap), ep(e), castle(c) {}
    Move(const Move &base, Piece p)
        : from(base.from), to(base.to), self(base.self), promo(p), capture(base.capture),
          ep(base.ep), castle(base.castle) {}
};

struct Undo {
    Move move{};
    Piece captured = EMPTY;
    uint8_t epSquare = 64;
    uint8_t castling = 0;
    uint8_t halfmove = 0;
    uint64_t key = 0;
};

class Board { // TODO: Stalemate check.
private:
    uint64_t pieces[2][6]{};
    uint64_t occ[2]{};
    Color toMove = WHITE;
    uint8_t castling = 0;
    uint8_t epSquare = 64;
    uint8_t halfmove = 0;
    uint16_t fullmove = 1;

    std::vector<Undo> history;
    uint64_t key = 0;

    void putPiece(Color c, Piece t, uint8_t sq);
    void removePiece(Color c, Piece t, uint8_t sq);

    void slide(uint8_t sq, const int *dirs, Piece p, std::vector<Move> &moves, int n) const;
    void generateMoves(uint8_t sq, std::vector<Move> &moves) const;

    friend bool Notation::fromFen(const std::string &fen, Board &board);

public:
    // Board();
    static constexpr const char *pcs = "pbnrqk";

    void reset();

    Color current() const { return toMove; }
    uint64_t occupied(Color c) { return occ[c]; }
    uint8_t enPassant() const { return epSquare; }
    uint64_t pieceBB(Color c, Piece t) const { return pieces[c][t]; }
    uint64_t hashKey() const { return key; }

    bool isEmpty(uint8_t sq) const { return !(((occ[0] | occ[1]) >> sq) & 1); }
    bool isOpp(uint8_t sq) const { return (occ[toMove == WHITE ? BLACK : WHITE] >> sq) & 1; };
    bool isSame(uint8_t sq) const { return (occ[toMove] >> sq) & 1; };

    Piece getPiece(Color c, uint8_t sq) const;
    bool sqAttacked(uint8_t sq) const;
    bool isChecked();
    bool isCheckmate();

    void makeMove(const Move &move);
    void undoMove();
    void legalMoves(uint8_t sq, std::vector<Move> &moves);

    void print() const;
};
