#pragma once
#include "chess/pieces.hpp"
#include "chess/board.hpp"
#include "chess/search.hpp"
#include <string>

char file_notation(int square);
char rank_notation(int square);
std::string square_notation(int square);
char piece_symbol(PieceType piece_type, Player player);
void bitboard_draw(std::uint64_t bitboard, int special_square);

template <typename type>
std::string move_lan(type move, bool uppercase_promotion);
template <typename type>
std::string move_san(type move, const Board &board);
void pv_print(const PVTable& table);

Board board_from_fen(std::string fen, const ZobristNumbers zobrist_numbers); // might wanna make fen const
std::string board_to_fen(const Board& board);
class FenException : public std::runtime_error {
public:
    FenException(std::string message);
};
Board board_startpos(const ZobristNumbers zobrist_numbers);
MoveAny board_find_move_by_lan(std::string lan, const Board& board);
bool board_is_checkmate(Board board);
/*template <typename type>
bool board_is_move_pseudolegal(type move, const Board& board);*/
