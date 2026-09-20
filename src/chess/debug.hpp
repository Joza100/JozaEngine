#pragma once
#include <string>
#include <variant>
#include <cstdint>
//maybe add an ifndef ndebug and also fix debug.cpp to not get included as well; idk what this means

class Board;
struct NormalMove;
struct CaptureMove;
struct CastleMove;
struct EnpassantMove;
struct PromotionMove;
struct PromotionCaptureMove;
using MoveAny =
std::variant<
    std::monostate,
    NormalMove, 
    CaptureMove, 
    CastleMove, 
    EnpassantMove, 
    PromotionMove, 
    PromotionCaptureMove
>;
void debug_print_illegal_move(const Board& board, MoveAny move_any);

#ifndef NDEBUG
extern thread_local std::string last_move_type;
extern thread_local bool make_or_unmake;
#endif
void debug_bitboard_set(std::uint64_t bitboard, std::uint64_t position);
void debug_bitboard_unset(std::uint64_t bitboard, std::uint64_t position);