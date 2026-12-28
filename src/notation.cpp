#include "notation.h"
#include "board.h"
#include "zobrist.h"
#include <sstream>

bool Notation::fromFen(const std::string &fen, Board &board) {
    board.reset();
    std::istringstream in(fen);
    std::string placement, side, castle, ep;
    int half, full;
    in >> placement;
    if (!(in >> side)) { side = "w"; }
    if (!(in >> castle)) { castle = ""; }
    if (!(in >> ep)) { ep = ""; }

    if (in >> half) {
        if (half < 0) {
            half = 0;
        } else if (half > 150) {
            half = 150;
        }
        board.halfmove = static_cast<uint8_t>(half);
    }
    if (in >> full) {
        if (full < 1) { full = 1; }
        board.fullmove = static_cast<uint16_t>(full);
    }

    int r = 7, f = 0;
    for (char ch : placement) {
        if (ch == '/') {
            r--;
            f = 0;
        } else if (isdigit(ch)) {
            f += ch - '0';
            if (f > 8) { return false; }
        } else {
            if (f > 7) { return false; }
            Color c = isupper(ch) ? WHITE : BLACK;
            const char *tt = strchr(board.pcs, tolower(ch));
            if (tt == nullptr) { return false; }
            Piece t = static_cast<Piece>(tt - board.pcs);
            board.putPiece(c, t, r * 8 + f);
            f++;
        }
        if (r < 0) { return false; }
    }
    if (r != 0) { return false; }

    if (side == "w") {
        board.toMove = WHITE;
    } else if (side == "b") {
        board.toMove = BLACK;
    } else {
        return false;
    }

    for (char ch : castle) {
        if (ch == 'K') {
            board.castling |= WHITE_KING;
        } else if (ch == 'Q') {
            board.castling |= WHITE_QUEEN;
        } else if (ch == 'k') {
            board.castling |= BLACK_KING;
        } else if (ch == 'q') {
            board.castling |= BLACK_QUEEN;
        }
    }

    if (ep.length() == 2) {
        f = ep[0] - 'a';
        r = ep[1] - '1';
        if (f < 0 || f > 7 || r < 0 || r > 7) { return false; }
        board.epSquare = r * 8 + f;
    }

    if (side == "b") { board.key ^= Zobrist::side; }
    board.key ^= Zobrist::castle[board.castling];
    if (board.epSquare != 64) { board.key ^= Zobrist::ep[board.epSquare % 8]; }

    return true;
}

std::string Notation::toShortNotation(int m, const Board &board, const std::vector<Move> &moves) {
    std::string notation;
    Piece p = moves[m].self;
    if (p != PAWN) {
        notation += (board.current() == WHITE) ? toupper(board.pcs[p]) : board.pcs[p];
    }
    bool fCheck = false;
    bool rCheck = false;
    for (int i = 0; i < (int)moves.size(); i++) {
        if (i == m) { continue; }
        if (moves[i].self == p && moves[m].to == moves[i].to) {
            if (moves[m].from % 8 != moves[i].from % 8) {
                fCheck = true;
            } else {
                rCheck = true;
            }
        }
    }
    if (fCheck) { notation += 'a' + moves[m].from % 8; }
    if (rCheck) { notation += '1' + moves[m].from / 8; }
    if (moves[m].capture) {
        if (p == PAWN && !fCheck) { notation += 'a' + moves[m].from % 8; }
        notation += 'x';
    }
    notation += 'a' + moves[m].to % 8;
    notation += '1' + moves[m].to / 8;
    Piece promo = moves[m].promo;
    if (promo != EMPTY) {
        notation += '=';
        notation += (board.current() == WHITE) ? toupper(board.pcs[promo]) : board.pcs[promo];
    }
    return notation;
}

bool Notation::fromLongNotation(const std::string &notation, const Board &board, Move &move) {
    if (notation.length() < 4 || notation.length() > 5) { return false; }

    int f_file = notation[0] - 'a';
    int f_rank = notation[1] - '1';
    int t_file = notation[2] - 'a';
    int t_rank = notation[3] - '1';

    if (f_file < 0 || f_file > 7 || f_rank < 0 || f_rank > 7 || t_file < 0 || t_file > 7 ||
            t_rank < 0 || t_rank > 7) {
        return false;
    }

    int from = f_rank * 8 + f_file;
    int to = t_rank * 8 + t_file;

    Piece self = board.getPiece(board.current(), from);
    if (self == EMPTY) { return false; }

    Color opp = (board.current() == WHITE) ? BLACK : WHITE;
    bool capture = (board.getPiece(opp, to) != EMPTY);

    bool ep = false;
    if (self == PAWN && to == board.enPassant()) {
        capture = true;
        ep = true;
    }

    bool castle = false;
    if (self == KING && std::abs(f_file - t_file) == 2) { castle = true; }

    move = Move(from, to, self, capture, ep, castle);

    if (notation.length() == 5) {
        char p_char = notation[4];
        if (p_char == 'b') {
            move.promo = BISHOP;
        } else if (p_char == 'n') {
            move.promo = KNIGHT;
        } else if (p_char == 'r') {
            move.promo = ROOK;
        } else if (p_char == 'q') {
            move.promo = QUEEN;
        } else {
            return false;
        }
    }

    return true;
}

std::string Notation::toLongNotation(const Move &move) {
    std::string result;
    result.reserve(5);

    result += static_cast<char>('a' + (move.from % 8));
    result += static_cast<char>('1' + (move.from / 8));

    result += static_cast<char>('a' + (move.to % 8));
    result += static_cast<char>('1' + (move.to / 8));

    switch (move.promo) {
    case QUEEN:
        result += 'q';
        break;
    case ROOK:
        result += 'r';
        break;
    case BISHOP:
        result += 'b';
        break;
    case KNIGHT:
        result += 'n';
        break;
    default:
        break;
    }
    return result;
}
