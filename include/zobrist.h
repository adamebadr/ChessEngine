#pragma once

#include <cstdint>
#include <random>

namespace Zobrist {
inline uint64_t piece[2][6][64], side, castle[16], ep[8];

inline void init() {
    std::mt19937_64 rng(12345);
    for (auto &c : piece) {
        for (auto &t : c) {
            for (auto &s : t) { s = rng(); }
        }
    }
    side = rng();
    for (auto &x : castle) { x = rng(); }
    castle[0] = 0;
    for (auto &x : ep) { x = rng(); }
}
} // namespace Zobrist
