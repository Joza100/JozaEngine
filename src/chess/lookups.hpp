#pragma once
#include "pieces.hpp"
#include <cstdint>
#include <array>
#include <vector>
#include <cassert>

struct Lookup {
    std::uint64_t mask;
    // In case of lookup_king, sets bits which are castle moves, for pawns, sets bit for enpassant, 0 for everything else
    std::uint64_t special_mask; 
};

class MagicTable {
private:
    std::vector<std::uint64_t> table;
    std::uint64_t magic;
    int bits;
public:
    MagicTable(){}
    MagicTable(std::vector<std::uint64_t> table, std::uint64_t magic, int bits) : table(table), magic(magic), bits(bits) {}
    std::uint64_t get(std::uint64_t composite) const;
}; 

extern const std::array<std::uint64_t, 64> rook_masks;
extern const std::array<std::uint64_t, 64> bishop_masks;
extern const std::array<std::uint64_t, 64> wpawn_move_masks;
extern const std::array<std::uint64_t, 64> wpawn_cap_masks;
extern const std::array<std::uint64_t, 64> bpawn_move_masks;
extern const std::array<std::uint64_t, 64> bpawn_cap_masks;
extern const std::array<std::uint64_t, 64> king_lut;
extern const std::array<std::uint64_t, 64> knight_lut;
extern const std::array<MagicTable, 64> rook_lut;
extern const std::array<MagicTable, 64> bishop_lut;

static inline Lookup lookup_piece(PieceType type, int square, std::uint64_t composite){
    assert((square >= 0 && square < 64) || "Invalid square in lookup()");
    composite = composite & ~(1ull << square);
    
    Lookup lookup{};
    switch (type){
        case PieceType::knight:
            lookup.mask = knight_lut[square];
            break;
        case PieceType::rook:
            lookup.mask = rook_lut[square].get(composite & rook_masks[square]);
            break;
        case PieceType::bishop:
            lookup.mask = bishop_lut[square].get(composite & bishop_masks[square]);
            break;
        case PieceType::queen:
            lookup.mask = (bishop_lut[square].get(composite & bishop_masks[square])) | (rook_lut[square].get(composite & rook_masks[square]));
            break;
        case PieceType::king:
            assert(!"For king lookup, use lookup_king()");
            break;
        case PieceType::pawn:
            assert(!"For pawn lookup, use lookup_pawn()");
            break;
        default:
            assert(!"Wrong PieceType in lookup()");
            break;
    }
    return lookup;
}
static inline Lookup lookup_pawn(Player player, int square, std::uint64_t composite, std::uint64_t enpassant){
    assert((square >= 0 && square < 64) || "Invalid square in lookup_pawn()");
    composite = composite & ~(1ull << square);

    Lookup lookup = {};
    std::uint64_t combined = composite | enpassant; 
    if (player == Player::white){
        std::uint64_t move_restriction = composite | ((composite & 0xFF0000ull) << 8);
        lookup.mask = (wpawn_move_masks[square] & ~move_restriction) | (wpawn_cap_masks[square] & combined);
        lookup.special_mask = wpawn_cap_masks[square] & enpassant;
    } else if (player == Player::black){
        std::uint64_t move_restriction = composite | ((composite & 0xFF0000000000ull) >> 8);
        lookup.mask = (bpawn_move_masks[square] & ~move_restriction) | (bpawn_cap_masks[square] & combined);
        lookup.special_mask = bpawn_cap_masks[square] & enpassant;
    } else {
        assert(!"Invalid player in lookup_pawn()");
    }
    lookup.special_mask |= lookup.mask & (0xFFull | (0xFFull << 56)); // PROMOTION
    return lookup;
}
static inline Lookup lookup_pawn_attacks(Player player, int square){
    assert((square >= 0 && square < 64) || "Invalid square in lookup_pawn_attacks()");
    
    Lookup lookup = {};
    if (player == Player::white){
        lookup.mask = wpawn_cap_masks[square];
    } else if (player == Player::black){
        lookup.mask = bpawn_cap_masks[square];
    } else {
        assert(!"Invalid player in lookup_pawn_attacks()");
    }
    return lookup;
}
static inline Lookup lookup_king(Player player, int square, std::uint64_t composite, std::array<bool, 4> castle_rights){
    assert((square >= 0 && square < 64) || "Invalid square in lookup_king()");
    assert(player == Player::white || player == Player::black);
    #ifndef NDEBUG
    static const std::array<std::uint64_t, 4> assert_piece_masks = {0b10010000ull, 0b00010001ull, 0b10010000ull << 56, 0b00010001ull << 56}; 
    for (int i = 0; i < 4; i++){
        assert(!castle_rights[i] || ((composite & assert_piece_masks[i]) == assert_piece_masks[i]));
    }
    #endif

    Lookup lookup = {king_lut[square], 0};

    static const std::array<std::uint64_t, 4> rank_masks = {0b11111111ull, 0b11111111ull, 0b11111111ull << 56, 0b11111111ull << 56};
    static const std::array<std::uint64_t, 4> castle_piece_masks = {0b10011111ull, 0b11110001ull, 0b10011111ull << 56, 0b11110001ull << 56};
    static const std::array<std::uint64_t, 4> castle_move_masks = {0b01000000ull, 0b00000100ull, 0b01000000ull << 56, 0b00000100ull << 56};
    int castle_i; 
    if (player == Player::white){
        castle_i = 0;
    } else {
        castle_i = 2;
    }
    for (int i = castle_i; i < castle_i + 2; i++){
        if (castle_rights[i] && ((composite & rank_masks[i] & ~castle_piece_masks[i]) == 0)){
            lookup.mask |= castle_move_masks[i];
            lookup.special_mask |= castle_move_masks[i];
        }
    }
    return lookup;
}
