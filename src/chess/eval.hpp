#pragma once 
#include "board.hpp"
#include "chess/bitboard.hpp"
#include "chess/pieces.hpp"
#include <array>

static inline std::array<float, 64> mirror_table(std::array<float, 64> table){
    std::array<float, 64> mirrored;
    for (int rank = 0; rank < 8; rank++){
        std::copy(table.begin() + rank * 8,
        table.begin() + rank * 8 + 8, 
        mirrored.begin() + 56 - rank * 8);
    }
    return mirrored;
}

static inline constexpr std::array<float, 6> piece_values = {10000, 900, 500, 320, 300, 100};
static inline float eval_pieces(const Board& board, Player player){
    float material = 0;
    const static std::array<float, 64> king_table{
        -30,-40,-40,-50,-50,-40,-40,-30,
        -30,-40,-40,-50,-50,-40,-40,-30,
        -30,-40,-40,-50,-50,-40,-40,-30,
        -30,-40,-40,-50,-50,-40,-40,-30,
        -20,-30,-30,-40,-40,-30,-30,-20,
        -10,-20,-20,-20,-20,-20,-20,-10,
        20, 20,  0,  0,  0,  0, 20, 20,
        20, 40, 35,  0,  0, 5, 40, 20
    };
    const static std::array<float, 64> queen_table{
        -20,-10,-10, -5, -5,-10,-10,-20,
        -10,  0,  0,  0,  0,  0,  0,-10,
        -10,  0,  5,  5,  5,  5,  0,-10,
        -5,  0,  5,  5,  5,  5,  0, -5,
        0,  0,  5,  5,  5,  5,  0, -5,
        -10,  5,  5,  5,  5,  5,  0,-10,
        -10,  0,  5,  5,  4,  0,  0,-10,
        -20,-10,-10, 4, 0,-10,-10,-20
    };
    const static std::array<float, 64> bishop_table{ 
        -20,-10,-10,-10,-10,-10,-10,-20,
        -10,  0,  0,  0,  0,  0,  0,-10,
        -10,  0,  5, 10, 10,  5,  0,-10,
        -10,  5,  5, 10, 10,  5,  5,-10,
        -10,  0, 10, 10, 10, 10,  0,-10,
        -10, 10, 10, 10, 10, 10, 10,-10,
        -10,  10,  0,  0,  0,  0, 10,-10,
        -20,-10,-20,-10,-10,-20,-10,-20,
    };
    const static std::array<float, 64> knight_table{
        -50,-40,-30,-30,-30,-30,-40,-50, 
        -40,-20,  0,  0,  0,  0,-20,-40,
        -30,  0, 10, 15, 15, 10,  0,-30,
        -30,  5, 15, 20, 20, 15,  5,-30,
        -30,  0, 15, 20, 20, 15,  0,-30,
        -30,  5, 10, 15, 15, 10,  5,-30,
        -40,-20,  0,  5,  5,  0,-20,-40,
        -50,-30,-30,-30,-30,-30,-30,-50, 
    };
    const static std::array<float, 64> rook_table{
        0,  0,  0,  0,  0,  0,  0,  0,
        5, 10, 10, 10, 10, 10, 10,  5,
        -5,  0,  0,  0,  0,  0,  0, -5,
        -5,  0,  0,  0,  0,  0,  0, -5,
        -5,  0,  0,  0,  0,  0,  0, -5,
        -5,  0,  0,  0,  0,  0,  0, -5,
        -5,  0,  0,  0,  0,  0,  0, -5,
        0,  0,  0,  5,  5,  0,  0,  0
    }; 
    const static std::array<float, 64> pawn_table{ 
        0,  0,  0,  0,  0,  0,  0,  0,
        50, 50, 50, 50, 50, 50, 50, 50,
        10, 10, 20, 30, 30, 20, 10, 10,
        5,  5, 10, 25, 25, 10,  5,  5,
        0,  0,  0, 20, 20,  0,  0,  0,
        5, -5,-10,  0,  0,-10, -5,  5,
        5, 10, 10,-20,-20, 10, 10,  5,
        0,  0,  0,  0,  0,  0,  0,  0
    };
    const static std::array<std::array<float, 64>, 6> black_tables{{
        king_table, queen_table, rook_table, bishop_table, knight_table, pawn_table
    }};
    const static std::array<std::array<float, 64>, 6> white_tables{{
        mirror_table(king_table), mirror_table(queen_table), mirror_table(rook_table),
        mirror_table(bishop_table), mirror_table(knight_table), mirror_table(pawn_table)
    }};
    assert (player == Player::white || player == Player::black);
    if (player == Player::white){
        board.iterate_white_pieces([&material](std::uint64_t bitboard, PieceType piece_type){
            material += bitboard_count_ones(bitboard) * piece_values[piece_type];
            ITERATE_BITBOARD(bitboard, ls1b){
                material += white_tables[piece_type][bitboard_to_square(ls1b)];
            }
        });
    } else {
        board.iterate_black_pieces([&material](std::uint64_t bitboard, PieceType piece_type){
            material += bitboard_count_ones(bitboard) * piece_values[piece_type];
            ITERATE_BITBOARD(bitboard, ls1b){
                material += black_tables[piece_type][bitboard_to_square(ls1b)];
            }
        });
    }
    return material;
}

static constexpr std::uint64_t file_as_ones(int file){
    std::uint64_t bitboard = 0ull;
    for (int rank = 0; rank < 8; rank++){
        bitboard |= 1ull << (rank * 8 + file);
    }
    return bitboard;
}
static constexpr std::array<std::uint64_t, 8> files_as_ones = {
    file_as_ones(0),
    file_as_ones(1),
    file_as_ones(2),
    file_as_ones(3),
    file_as_ones(4),
    file_as_ones(5),
    file_as_ones(6),
    file_as_ones(7)
};
static inline float eval_pawn_structure(const Board& board, Player player){
    static const float isolated_penalty = -20;
    static const float double_isolated_penalty = -80;
    static const float triple_isolated_penalty = -160;
    float eval = 0;
    int last_count = 0;
    bool last_isolated = false;
    for (int file = 0; file < 8; file++){
        std::uint64_t pawns_on_file = 
            board.get_pieces()[PieceType::pawn] 
            & board.get_composites()[player]
            & files_as_ones[file];
        int pawn_count = bitboard_count_ones(pawns_on_file);
        if (last_isolated && pawn_count == 0){
            if (last_count == 1){
                eval += isolated_penalty;
            } else if (last_count == 2){
                eval += double_isolated_penalty;
            } else if (last_count >= 3){
                eval += triple_isolated_penalty;
            } else {
                assert(!"Shouldn't be here");
            }
        }
        last_isolated = last_count == 0 && pawn_count >= 1;
        last_count = pawn_count;
    }
    return eval;
}
static inline float eval_rooks(const Board& board, Player player){
    float eval = 0;
    for (int file = 0; file < 8; file++){
        std::uint64_t pawns_on_file = 
            board.get_pieces()[PieceType::pawn] 
            & board.get_composites()[player]
            & files_as_ones[file];
        std::uint64_t rooks_on_file = 
            board.get_pieces()[PieceType::rook] 
            & board.get_composites()[player]
            & files_as_ones[file];
        if (pawns_on_file > 0 && rooks_on_file > 0){
            eval -= 5;
        }
    }
    return eval;
}
static inline float eval_castle_rights(const Board& board, Player player){
    float eval = 0;
    if (player == Player::white){
        if (board.get_castle_rights()[0]){
            eval += 10;
        }
        if (board.get_castle_rights()[1]){
            eval += 10;
        }
    }
    if (player == Player::black){
        if (board.get_castle_rights()[2]){
            eval += 10;
        }
        if (board.get_castle_rights()[3]){
            eval += 10;
        }
    }
    return eval;
}

// king safety and castling rights,
// pawn structure 
// maybe connected rooks(maybe)
// mobiltiy (maybe)
static inline float evaluate(const Board& board){
    float wmat = eval_pieces(board, Player::white);
    float bmat = eval_pieces(board, Player::black);
    float wps = eval_pawn_structure(board, Player::white);
    float bps = eval_pawn_structure(board, Player::black);
    float wr = eval_rooks(board, Player::white);
    float br = eval_rooks(board, Player::black);
    float wcr = eval_castle_rights(board, Player::white);
    float bcr = eval_castle_rights(board, Player::black);
    float eval = wmat - bmat + wps - bps + wr - br + wcr - bcr;
    return board.get_current_player() == Player::white ? eval : -eval;
}