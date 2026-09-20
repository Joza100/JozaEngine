#include "chess/debug.hpp"
#include "interface/utils.hpp"
#include <iostream>

void debug_print_illegal_move(const Board &board, MoveAny move_any){
    std::cerr << "Printing trying illegal move: " << board_to_fen(board) << std::endl;
    std::cerr << move_lan(move_any, true) << " " << move_san(move_any, board) << std::endl;
    std::abort();
}

#ifndef NDEBUG
thread_local std::string last_move_type;
thread_local bool make_or_unmake;
#endif

void debug_bitboard_set(std::uint64_t bitboard, std::uint64_t position){
    #ifndef NDEBUG
    if (bitboard & position){
        std::cout << "Bitboard set error..." << std::endl;
        std::cout << "Last move type: " << last_move_type << " make or unmake: " << make_or_unmake << std::endl;
        std::cout << "bitboard: " << std::endl;
        bitboard_draw(bitboard, -1);
        std::cout << "start: " << std::endl;
        bitboard_draw(position, -1);
        std::abort();
    }
    #endif
}
void debug_bitboard_unset(std::uint64_t bitboard, std::uint64_t position){
    #ifndef NDEBUG
    if (!(bitboard & position)){
        std::cout << "Bitboard unset error..." << std::endl;
        std::cout << "Last move type: " << last_move_type << " make or unmake: " << make_or_unmake << std::endl;
        std::cout << "bitboard: " << std::endl;
        bitboard_draw(bitboard, -1);
        std::cout << "position: " << std::endl;
        bitboard_draw(position, -1);
        std::abort();
    }
    #endif
}