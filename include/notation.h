#pragma once

#include <string>
#include <vector>

class Board;
struct Move;

namespace Notation {
bool fromFen(const std::string &fen, Board &board);
std::string toFen(const Board &board);

bool fromShortNotation(const std::string &notation, const Board &board, Move &move);
std::string toShortNotation(int m, const Board &board, const std::vector<Move> &moves);

bool fromLongNotation(const std::string &notation, const Board &board, Move &move);
std::string toLongNotation(const Move &move);
} // namespace Notation
