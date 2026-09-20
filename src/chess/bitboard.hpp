#pragma once
#include "chess/debug.hpp"
#include <cstdint>
#include <cassert>

#define ITERATE_BITBOARD(bitboard, ls1b) \
    for (std::uint64_t tmp = bitboard, ls1b = tmp & -tmp; tmp != 0; tmp = tmp & ~ls1b, ls1b = tmp & -tmp)


static inline int bitboard_count_ones(std::uint64_t mask){
    int count = 0;
    ITERATE_BITBOARD(mask, _){
        count++;
    }
    return count;
}
static inline int bitboard_to_square(std::uint64_t bitboard){
    assert(bitboard != 0 && bitboard_count_ones(bitboard) == 1);
    return __builtin_ctzll(bitboard);
}
static inline std::uint64_t square_to_bitboard(int square){
    assert(square >= 0 && square < 64);
    return 1ull << square;
}

static inline int rank_from_square(int square){
    return square / 8;
}

static inline int file_from_square(int square){
    return square % 8;
}

static inline bool is_bitboard_square_set(std::uint64_t bitboard, int square) {
    return (bitboard >> square) & 1;
}

void bitboard_draw(std::uint64_t bitboard, int special_square);

static inline void bitboard_move(std::uint64_t& bitboard, std::uint64_t start, std::uint64_t end){
    debug_bitboard_unset(bitboard, start);
    debug_bitboard_set(bitboard, end);
    bitboard = (bitboard & ~start) | end;
}
static inline void bitboard_set(std::uint64_t& bitboard, std::uint64_t position){
    debug_bitboard_set(bitboard, position);
    bitboard = bitboard | position;
}
static inline void bitboard_unset(std::uint64_t& bitboard, std::uint64_t position){
    debug_bitboard_unset(bitboard, position);
    bitboard = bitboard & ~position;
}
