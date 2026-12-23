#include "board.h"
#include <iostream>


void Board::putPiece(Color c, Piece t, int sq) {
    uint64_t toBit = 1ULL << sq;
    pieces[c][t] |= toBit;
}

void Board::removePiece(Color c, Piece t, int sq) {
    uint64_t toBit = 1ULL << sq;
    pieces[c][t] &= ~toBit;
}

void Board::slide(int sq, const int *dirs, Piece p, std::vector<Move> &moves, int n) const {
    for (int i=0; i<n; i++) {
        int dir = dirs[i];
        int csq = sq;
        while (true) {
            int nsq = csq+dir;
            if (nsq<0 || nsq>63) break;
            if (abs(nsq%8-csq%8)>1) break;
            if (isEmpty(nsq)) moves.push_back(Move(sq, nsq, p));
            else if (isOpp(nsq)) {
                moves.push_back(Move(sq, nsq, p, true));
                break;
            }
            else {
                break;
            }
            csq = nsq;
        }
    }
}

void Board::generateMoves(int sq, std::vector<Move> &moves) const {
    Piece p = getPiece(toMove, sq);

    if (p==PAWN) {
        int dir = (toMove==WHITE) ? 8 : -8;
        int start = (toMove==WHITE) ? 1 : 6;
        int promo = (toMove==WHITE) ? 7 : 0;
        if (isEmpty(sq+dir)) {
            Move move(sq, sq+dir, p);
            if ((sq+dir)/8==promo)
                for (Piece t : {BISHOP, KNIGHT, ROOK, QUEEN})
                    moves.push_back(Move(move, t));
            else {
                moves.push_back(move);
                if (sq/8==start&&isEmpty(sq+2*dir))
                    moves.push_back(Move(sq, sq+2*dir, p));
                }
        }
        for (int i=-1; i<=1; i+=2) {
            int f = sq%8+i;
            if (f<0||f>7) continue;
            if (isOpp(sq+dir+i)) {
                Move move(sq, sq+dir+i, p, true);
                if ((sq+dir)/8==promo)
                    for (Piece t : {BISHOP, KNIGHT, ROOK, QUEEN})
                        moves.push_back(Move(move, t));
                else
                    moves.push_back(move);
            }
        }


        if (epSquare!=64 && abs(epSquare-(sq+dir))==1)
            moves.push_back(Move(sq, epSquare, p, true, true));
    }
    if (p==BISHOP) {
        int dirs[4] = {-9, -7, 7, 9};
        slide(sq, dirs, p, moves, 4);
    }
    if (p==KNIGHT) {
        int dirs[8] = {-17, -15, -10, -6, 6, 10, 15, 17};
        for (int i=0; i<8; i++) {
            int nsq = sq+dirs[i];
            if (nsq<0 || nsq>63) continue;
            if (abs(nsq%8-sq%8)>2) continue;
            if (!isSame(nsq)) moves.push_back(Move(sq, nsq, p, isOpp(nsq)));
        }
    }
    if (p==ROOK) {
        int dirs[4] = {-8, -1, 1, 8};
        slide(sq, dirs, p, moves, 4);
    }
    if (p==QUEEN) {
        int dirs[8] = {-9, -8, -7, -1, 1, 7, 8, 9};
        slide(sq, dirs, p, moves, 8);
    }
    if (p==KING) {
        int dirs[8] = {-9, -8, -7, -1, 1, 7, 8, 9};
        for (int i=0; i<8; i++) {
                int nsq = sq+dirs[i];
            if (nsq<0 || nsq>63) continue;
            if (abs(nsq%8-sq%8)>1) continue;
            if (!isSame(nsq)) moves.push_back(Move(sq, nsq, p, isOpp(nsq)));
        }
    }
}

void Board::reset() {
    for (auto &side : pieces) for (auto &piece : side) piece = 0;
    toMove = WHITE;
    castling = 0;
    epSquare = 64;
    halfmove = 0;
    fullmove = 1;
}

Piece Board::getPiece(Color c, int sq) const {
    uint64_t toBit = 1ULL << sq;
    for (int t=0; t<6; t++)
        if (pieces[c][t]&toBit) return static_cast<Piece>(t);
    return EMPTY;
}

bool Board::isEmpty(int sq) const {
    return getPiece(WHITE, sq)==EMPTY&&getPiece(BLACK, sq)==EMPTY;
}

bool Board::isOpp(int sq) const {
    Color opp = (toMove==WHITE) ? BLACK : WHITE;
    return getPiece(opp, sq)!=EMPTY;
}

bool Board::isSame(int sq) const {
    return getPiece(toMove, sq)!=EMPTY;
}

bool Board::isChecked() {
    Color toMv = toMove;
    toMove = (toMove==WHITE) ? BLACK : WHITE;
    int king = __builtin_ctzll(pieces[toMv][KING]);
    bool attacked = sqAttacked(king);
    toMove = toMv;
    return attacked;
}

bool Board::isCheckmate() {
    std::vector<Move> moves;
    for (int i=0; i<64; i++) {
        legalMoves(i, moves);
    }
    return moves.empty()&&isChecked();
}

void Board::makeMove(const Move &move) {
    Color opp = (toMove==WHITE) ? BLACK : WHITE;
    Undo u{move, EMPTY, epSquare, castling, halfmove};
    if (move.ep) {
        removePiece(opp, PAWN, move.to + (toMove==WHITE ? -8 : 8));
        u.captured = PAWN;
    }
    else {
        if (isOpp(move.to)) {
            Piece p = getPiece(opp, move.to);
            removePiece(opp, p, move.to);
            u.captured = p;
        }
    }
    removePiece(toMove, move.self, move.from);
    putPiece(toMove, move.promo == EMPTY ? move.self : move.promo, move.to);
    halfmove = (move.self==PAWN || u.captured!=EMPTY) ? halfmove = 0 : halfmove+1;
    toMove = opp;
    history.push_back(u);
}

void Board::undoMove() {
    Undo u = history.back();
    history.pop_back();
    Move &move = u.move;
    toMove = (toMove == WHITE) ? BLACK : WHITE;
    Color opp = (toMove == WHITE) ? BLACK : WHITE;
    castling = u.castling;
    epSquare = u.epSquare;
    halfmove = u.halfmove;

    removePiece(toMove, move.promo == EMPTY ? move.self : move.promo, move.to);
    putPiece(toMove, move.self, move.from);
    if (u.captured != EMPTY)
        putPiece(opp, u.captured, move.ep ? move.to + (toMove==WHITE ? -8 : 8) : move.to);
}

void Board::legalMoves(int sq, std::vector<Move> &moves) {
    std::vector<Move> pseudo;
    generateMoves(sq, pseudo);
    Color toMv = toMove;
    for (Move &move : pseudo) {
        makeMove(move);
        int king = __builtin_ctzll(pieces[toMv][KING]);
        bool illegal = sqAttacked(king);
        undoMove();
        if (!illegal) moves.push_back(move);
    }
}

bool Board::sqAttacked(int sq) const {
    std::vector<Move> moves;
    for (int i=0; i<64; i++) {
        generateMoves(i, moves);
    }
    for (Move &move : moves) {
        if (move.to==sq)
            return true;
    }
    return false;
}

void Board::print() const {
    for (int rank = 7; rank >= 0; rank--) {
        std::cout << rank + 1 << "  ";
        for (int file = 0; file < 8; file++) {
            int sq = rank * 8 + file;
            char ch = '.';

            for (int c = 0; c < 2; c++) {
                for (int t = 0; t < 6; t++) {
                    if ((pieces[c][t] >> sq) & 1ULL) {
                        ch = pcs[t];
                        if (c == 0) ch = std::toupper(ch); 
                    }
                }
            }
            std::cout << ch << ' ';
        }
        std::cout << '\n';
    }
    std::cout << "\n   a b c d e f g h\n";
    
}


