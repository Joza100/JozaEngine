#pragma once
#include "containers.hpp"
#include "pieces.hpp"
#include "lookups.hpp"
#include "bitboard.hpp"
#include <array>
#include <cstdint>
#include <cassert>
#include <variant>
#include <algorithm>
#include <type_traits>
#include <cassert>
#include <map>
#include <random>
#include <map>

struct NormalMove {
    std::uint64_t start;
    std::uint64_t end;
    PieceType piece_type;
};
struct CaptureMove {
    std::uint64_t start;
    std::uint64_t end;
    PieceType piece_type;
    PieceType captured_type;
};
struct CastleMove {
    std::uint64_t start;
    std::uint64_t end;
    std::uint64_t rook_start;
    std::uint64_t rook_end;
};
struct EnpassantMove {
    std::uint64_t start;
    std::uint64_t end;
    std::uint64_t capture;
};
struct PromotionMove {
    std::uint64_t start;
    std::uint64_t end;
    PieceType promotion_type;
};
struct PromotionCaptureMove {
    std::uint64_t start;
    std::uint64_t end;
    PieceType promotion_type;
    PieceType captured_type;
};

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

struct MoveList { // Should maybe make them private and switch only to get_list()?
    StaticList<NormalMove, 128> normal_moves;
    StaticList<CaptureMove, 128> capture_moves;
    StaticList<CastleMove, 2> castle_moves;
    StaticList<EnpassantMove, 2> enpassant_moves;
    StaticList<PromotionMove, 40> promotion_moves;
    StaticList<PromotionCaptureMove, 56> promotion_capture_moves;
    template <typename T>
    constexpr auto& get_list();
    template <typename T>
    void add(T move);
    inline void clear();
};
using AttackMasks = std::array<std::uint64_t, 64>;

struct UnmakeData {
    std::array<bool, 4> castle_rights;
    std::uint64_t enpassant;
    int halfmove_clock;
};

struct ZobristNumbers {
    std::array<std::array<std::uint64_t, 64>, 12> pieces;
    std::uint64_t is_black_turn;
    std::array<std::uint64_t, 4> castles;
    std::array<std::uint64_t, 8> enpassant_files;

    static const ZobristNumbers random();
};

class Board {
private:
    std::array<std::uint64_t, 6> pieces;
    std::array<std::uint64_t, 2> composites;
    std::array<bool, 4> castle_rights; //KING QUEEN king queen
    std::uint64_t enpassant;
    Player current_player;
    Player enemy_player;
    int ply;
    int halfmove_clock;

    bool illegal_position;
    DynamicStack<UnmakeData> unmake_stack;
    DynamicStack<std::uint64_t> move_history;

    //helper values
/*    std::uint64_t composite;
    std::uint64_t check_mask;

    void prepare_helpers();*/

    void move_piece(PieceType piece_type, std::uint64_t& composite_ref, std::uint64_t start, std::uint64_t end);
    void set_piece(PieceType piece_type, std::uint64_t& composite_ref, std::uint64_t position);
    void unset_piece(PieceType piece_type, std::uint64_t& composite_ref, std::uint64_t position);
    void swap_player();
    void update_castle_rights(Player player);
    void unmake_castle_rights(std::array<bool, 4> old_castle_rights);
    void change_enpassant(std::uint64_t new_enpassant);

    std::uint64_t calc_composite() const;
    std::uint64_t& current_composite();
    std::uint64_t& enemy_composite();
    const std::uint64_t& current_composite() const;
    const std::uint64_t& enemy_composite() const;

    std::uint64_t current_king() const;

    std::uint64_t calc_check_mask() const;

    ZobristNumbers zobrist_numbers;
    std::uint64_t hash;

    std::uint64_t calc_hash();

public:
    Board (std::array<std::uint64_t, 6> pieces, 
        std::array<std::uint64_t, 2> composites, 
        std::array<bool, 4> castle_rights, 
        std::uint64_t enpassant, 
        Player current_player,
        int ply, 
        int halfmove_clock, 
        ZobristNumbers zobrist_numbers);
    void gen_move_list(MoveList& move_list) const;
    void gen_attack_masks(AttackMasks& attack_masks);
    template <typename T>
    bool make_move(const T& move);     // bool so it returns true if legal, false otherwise, if false, must call unmake_move()!
    template <typename T>
    void unmake_move(const T& move);
    void make_nullmove();
    void unmake_nullmove();

    template <typename T>
    void iterate_current_pieces(const T& fn) const;
    template <typename T>
    void iterate_enemy_pieces(const T& fn) const;
    template <typename T>
    void iterate_white_pieces(const T& fn) const;
    template <typename T>
    void iterate_black_pieces(const T& fn) const;

    PieceType current_piece_at(std::uint64_t at) const;
    PieceType enemy_piece_at(std::uint64_t at) const;

    bool is_in_check() const;
    bool three_fold_repetition() const;
    bool two_fold_repetition() const;
    bool halfmove50() const;

    std::array<std::uint64_t, 6> get_pieces() const;
    std::array<std::uint64_t, 2> get_composites() const;
    std::array<bool, 4> get_castle_rights() const; //KING QUEEN king queen
    std::uint64_t get_enpassant() const;
    Player get_current_player() const;
    Player get_enemy_player() const;
    int get_ply() const;
    int get_halfmove_clock() const;
    int get_fullmove_counter() const;
    std::uint64_t get_hash() const;

};

template <typename T>
inline constexpr auto& MoveList::get_list(){
    if constexpr(std::same_as<T, NormalMove>){
        return normal_moves;
    } else if constexpr(std::same_as<T, CaptureMove>){
        return capture_moves;
    } else if constexpr(std::same_as<T, CastleMove>){
        return castle_moves;
    } else if constexpr(std::same_as<T, EnpassantMove>){
        return enpassant_moves;
    } else if constexpr(std::same_as<T, PromotionMove>){
        return promotion_moves;
    } else if constexpr(std::same_as<T, PromotionCaptureMove>){
        return promotion_capture_moves;
    } else {
        static_assert(false, "Wrong move type!");
    }
}

template <typename T>
inline void MoveList::add(T move){
    /*if constexpr(std::same_as<T, NormalMove>){
        normal_moves.add(move);
    } else if constexpr(std::same_as<T, CaptureMove>){
        capture_moves.add(move);
    } else if constexpr(std::same_as<T, CastleMove>){
        castle_moves.add(move);
    } else if constexpr(std::same_as<T, EnpassantMove>){
        enpassant_moves.add(move);
    } else if constexpr(std::same_as<T, PromotionMove>){
        promotion_moves.add(move);
    } else if constexpr(std::same_as<T, PromotionCaptureMove>){
        promotion_capture_moves.add(move);
    }*/
    get_list<T>().add(move);
}
inline void MoveList::clear(){
    normal_moves.clear();
    capture_moves.clear();
    castle_moves.clear();
    enpassant_moves.clear();
    promotion_moves.clear();
    promotion_capture_moves.clear();
}
inline Board::Board (
    std::array<std::uint64_t, 6> pieces,
    std::array<std::uint64_t, 2> composites,
    std::array<bool, 4> castle_rights, 
    std::uint64_t enpassant, 
    Player current_player, 
    int ply, 
    int halfmove_clock, 
    ZobristNumbers zobrist_numbers
) 
: pieces(pieces), composites(composites), 
  castle_rights(castle_rights), enpassant(enpassant), 
  current_player(current_player),
  enemy_player(current_player == Player::white ? Player::black : Player::white), 
  ply(ply), halfmove_clock(halfmove_clock), 
  illegal_position(false), 
  zobrist_numbers(zobrist_numbers)
{
    hash = calc_hash();
}

template <typename T>
inline bool Board::make_move(const T& move){
    static_assert(!std::is_same_v<T, MoveAny> && ! std::is_same_v<T, std::monostate>);
    assert(!illegal_position);
    #ifndef NDEBUG 
    last_move_type = typeid(T).name();
    make_or_unmake = true;
    #endif
    ply++;
    UnmakeData unmake_data{castle_rights, enpassant, halfmove_clock};
    unmake_stack.push(unmake_data);

    halfmove_clock++;
    change_enpassant(0ull);
    if constexpr (std::is_same_v<T, NormalMove>){
        move_piece(move.piece_type, current_composite(), move.start, move.end);
        if (move.piece_type == PieceType::pawn) {
            halfmove_clock = 0;
            if (move.end == (move.start << 16)){
                change_enpassant(move.start << 8);
            } else if (move.end == (move.start >> 16)){
                change_enpassant(move.start >> 8);
            }
        }
    } else if constexpr (std::is_same_v<T, CaptureMove>){
        unset_piece(move.captured_type, enemy_composite(), move.end);
        move_piece(move.piece_type, current_composite(), move.start, move.end);
        update_castle_rights(enemy_player);
        halfmove_clock = 0;
    } else if constexpr (std::is_same_v<T, CastleMove>){
        move_piece(PieceType::king, current_composite(), move.start, move.end);
        move_piece(PieceType::rook, current_composite(), move.rook_start, move.rook_end);
        
        static const std::array<uint64_t, 4> castle_paths = {0b01110000ull, 0b00011100ull, 0b01110000ull << 56, 0b00011100ull << 56};
        
        for (int i = 0; i < 4; i++){        // check if king is checked or square on path is attacked 
            if (move.end & castle_paths[i]){
                if (castle_paths[i] & calc_check_mask()){
                    illegal_position = true;
                    return false;
                }
            }
        }
    } else if constexpr (std::is_same_v<T, EnpassantMove>){
        move_piece(PieceType::pawn, current_composite(), move.start, move.end);
        unset_piece(PieceType::pawn, enemy_composite(), move.capture);
        halfmove_clock = 0;
    } else if constexpr (std::is_same_v<T, PromotionMove>){
        unset_piece(PieceType::pawn, current_composite(), move.start);
        set_piece(move.promotion_type, current_composite(), move.end);
        halfmove_clock = 0;
    } else if constexpr (std::is_same_v<T, PromotionCaptureMove>){
        unset_piece(PieceType::pawn, current_composite(), move.start);
        unset_piece(move.captured_type, enemy_composite(), move.end);
        set_piece(move.promotion_type, current_composite(), move.end);
        update_castle_rights(enemy_player); 
        halfmove_clock = 0;
    }

    update_castle_rights(current_player);

    if (calc_check_mask() & pieces[PieceType::king] & current_composite()){
        illegal_position = true;
        return false;
    }
    // Move is legal
    swap_player();
    move_history.push(hash);
    return true;
}
template <typename T>
inline void Board::unmake_move(const T& move){
    static_assert(!std::is_same_v<T, MoveAny>);
    ply--;
    UnmakeData unmake_data = unmake_stack.pop();
    unmake_castle_rights(unmake_data.castle_rights);
    change_enpassant(unmake_data.enpassant);
    halfmove_clock = unmake_data.halfmove_clock;
    if (illegal_position){
        illegal_position = false;
    } else {
        move_history.pop();
        swap_player();
    }
    #ifndef NDEBUG
    last_move_type = typeid(T).name();
    make_or_unmake = false;
    #endif
    if constexpr (std::is_same_v<T, NormalMove>){
        move_piece(move.piece_type, current_composite(), move.end, move.start);
    } else if constexpr (std::is_same_v<T, CaptureMove>){
        move_piece(move.piece_type, current_composite(), move.end, move.start);
        set_piece(move.captured_type, enemy_composite(), move.end);
    } else if constexpr (std::is_same_v<T, CastleMove>){
        move_piece(PieceType::king, current_composite(), move.end, move.start);
        move_piece(PieceType::rook, current_composite(), move.rook_end, move.rook_start);
    } else if constexpr (std::is_same_v<T, EnpassantMove>){
        move_piece(PieceType::pawn, current_composite(), move.end, move.start);
        set_piece(PieceType::pawn, enemy_composite(), move.capture);
    } else if constexpr (std::is_same_v<T, PromotionMove>){
        set_piece(PieceType::pawn, current_composite(), move.start);
        unset_piece(move.promotion_type, current_composite(), move.end);
    } else if constexpr (std::is_same_v<T, PromotionCaptureMove>){
        unset_piece(move.promotion_type, current_composite(), move.end);
        set_piece(PieceType::pawn, current_composite(), move.start);
        set_piece(move.captured_type, enemy_composite(), move.end);
    }
}
inline void Board::make_nullmove(){
    assert(!illegal_position && !is_in_check());

    ply++;
    UnmakeData unmake_data{castle_rights, enpassant, halfmove_clock};
    unmake_stack.push(unmake_data);

    change_enpassant(0ull);
    halfmove_clock++;
    
    swap_player();
    move_history.push(hash);
}
inline void Board::unmake_nullmove(){
    ply--;

    UnmakeData unmake_data = unmake_stack.pop();
    unmake_castle_rights(unmake_data.castle_rights);
    change_enpassant(unmake_data.enpassant);
    halfmove_clock = unmake_data.halfmove_clock;

    move_history.pop();
    swap_player();
}
inline void Board::move_piece(PieceType piece_type, std::uint64_t& composite_ref, std::uint64_t start, std::uint64_t end){
    bitboard_move(pieces[piece_type], start, end);
    bitboard_move(composite_ref, start, end);
    if (composite_ref == composites[0]){
        hash ^= zobrist_numbers.pieces[piece_type][bitboard_to_square(start)];
        hash ^= zobrist_numbers.pieces[piece_type][bitboard_to_square(end)];
    } else if (composite_ref == composites[1]){
        hash ^= zobrist_numbers.pieces[piece_type + 6][bitboard_to_square(start)];
        hash ^= zobrist_numbers.pieces[piece_type + 6][bitboard_to_square(end)];
    }
    assert(calc_hash() == hash);
}
inline void Board::set_piece(PieceType piece_type, std::uint64_t& composite_ref, std::uint64_t position){
    bitboard_set(pieces[piece_type], position);
    bitboard_set(composite_ref, position);
    if (composite_ref == composites[0]){
        hash ^= zobrist_numbers.pieces[piece_type][bitboard_to_square(position)];
    } else if (composite_ref == composites[1]){
        hash ^= zobrist_numbers.pieces[piece_type + 6][bitboard_to_square(position)];
    }
    assert(calc_hash() == hash);
}
inline void Board::unset_piece(PieceType piece_type, std::uint64_t& composite_ref, std::uint64_t position){
    bitboard_unset(pieces[piece_type], position);
    bitboard_unset(composite_ref, position);
    if (composite_ref == composites[0]){
        hash ^= zobrist_numbers.pieces[piece_type][bitboard_to_square(position)];
    } else if (composite_ref == composites[1]){
        hash ^= zobrist_numbers.pieces[piece_type + 6][bitboard_to_square(position)];
    }
    assert(calc_hash() == hash);
}
inline void Board::update_castle_rights(Player player){
    static const std::array<std::uint64_t, 4> castle_right_positions {0b10010000ull, 0b00010001ull, 0b10010000ull << 56, 0b00010001ull << 56};
    for(int i = player * 2; i < player * 2 + 2; i++){
        if (castle_rights[i] && (composites[player] & castle_right_positions[i]) != castle_right_positions[i]){
            castle_rights[i] = false;
            hash ^= zobrist_numbers.castles[i];
        }
    }
    assert(calc_hash() == hash);
}
inline void Board::unmake_castle_rights(std::array<bool, 4> old_castle_rights){
    for (int i = 0; i < 4; i++){
        if (castle_rights[i] != old_castle_rights[i]){
            hash ^= zobrist_numbers.castles[i];
        }
    }
    castle_rights = old_castle_rights;
    assert(calc_hash() == hash);
}
inline void Board::change_enpassant(std::uint64_t new_enpassant){
    if (enpassant){
        hash ^= zobrist_numbers.enpassant_files[file_from_square(bitboard_to_square(enpassant))];
    }
    if (new_enpassant){
        hash ^= zobrist_numbers.enpassant_files[file_from_square(bitboard_to_square(new_enpassant))];
    }
    enpassant = new_enpassant;
    assert(calc_hash() == hash);
}
template <typename T>
inline void Board::iterate_current_pieces(const T& fn) const {
    for (int i = 0; i < 6; i++){
        fn(pieces[i] & current_composite(), static_cast<PieceType>(i));
    }
}
template <typename T>
inline void Board::iterate_enemy_pieces(const T& fn) const {
    for (int i = 0; i < 6; i++){
        fn(pieces[i] & enemy_composite(), static_cast<PieceType>(i));
    }
}
template <typename T>
inline void Board::iterate_white_pieces(const T& fn) const {
    for (int i = 0; i < 6; i++){
        fn(pieces[i] & composites[Player::white], static_cast<PieceType>(i));
    }
}
template <typename T>
inline void Board::iterate_black_pieces(const T& fn) const {
    for (int i = 0; i < 6; i++){
        fn(pieces[i] & composites[Player::black], static_cast<PieceType>(i));
    }
}

inline void Board::swap_player(){
    std::swap(current_player, enemy_player);
    hash ^= zobrist_numbers.is_black_turn;
}
inline std::uint64_t& Board::current_composite() {
    return current_player == Player::white ? composites[0] : composites[1];
}
inline std::uint64_t& Board::enemy_composite() {
    return enemy_player == Player::white ? composites[0] : composites[1];
}
inline const std::uint64_t& Board::current_composite() const {
    return current_player == Player::white ? composites[0] : composites[1];
}
inline const std::uint64_t& Board::enemy_composite() const {
    return enemy_player == Player::white ? composites[0] : composites[1];
}
inline std::uint64_t Board::current_king() const {
    return pieces[PieceType::king] & current_composite();
}
inline bool Board::is_in_check() const {
    return current_king() & calc_check_mask();
}
inline bool Board::three_fold_repetition() const {
    int count = 1;
    for (int i = move_history.stack.size() - 3; i >= 0; i -= 2){
        if (move_history.stack[i] == hash){
            count++;
        }
    }
    return count >= 3;
}
inline bool Board::two_fold_repetition() const {
    int count = 1;
    for (int i = move_history.stack.size() - 3; i >= 0; i -= 2){
        if (move_history.stack[i] == hash){
            count++;
        }
    }
    return count >= 2;
}
inline bool Board::halfmove50() const {
    return halfmove_clock >= 50;
}
inline std::uint64_t Board::get_hash() const {
    return hash;
}
inline std::array<std::uint64_t, 6> Board::get_pieces() const {
    return pieces;
}
inline std::array<std::uint64_t, 2> Board::get_composites() const {
    return composites;
}
inline std::array<bool, 4> Board::get_castle_rights() const {
    return castle_rights;
} 
inline std::uint64_t Board::get_enpassant() const {
    return enpassant;
}
inline Player Board::get_current_player() const {
    return current_player;
}
inline Player Board::get_enemy_player() const {
    return enemy_player;
}
inline int Board::get_ply() const {
    return ply;
}
inline int Board::get_halfmove_clock() const {
    return halfmove_clock;
}

inline std::uint64_t Board::calc_hash(){
    std::uint64_t hash = 0ull;
    iterate_white_pieces([this, &hash](std::uint64_t bitboard, PieceType piece_type){
        ITERATE_BITBOARD(bitboard, ls1b){
            hash ^= zobrist_numbers.pieces[piece_type][bitboard_to_square(ls1b)];
        }
    });
    iterate_black_pieces([this, &hash](std::uint64_t bitboard, PieceType piece_type){
        ITERATE_BITBOARD(bitboard, ls1b){
            hash ^= zobrist_numbers.pieces[piece_type + 6][bitboard_to_square(ls1b)];
        }
    });
    if (current_player == Player::black){
        hash ^= zobrist_numbers.is_black_turn;
    }
    for (int i = 0; i < 4; i++){
        if (castle_rights[i]){
            hash ^= zobrist_numbers.castles[i];
        }
    }
    if (enpassant){
        hash ^= zobrist_numbers.enpassant_files[file_from_square(bitboard_to_square(enpassant))];
    }
    return hash;
}


/*inline void Board::prepare_helpers(){
    composite = calc_composite();
    check_mask = calc_check_mask();
}*/
inline void Board::gen_move_list(MoveList& move_list) const {
    assert(
        move_list.normal_moves.count == 0 && move_list.capture_moves.count == 0 &&
        move_list.castle_moves.count == 0 && move_list.enpassant_moves.count == 0 &&
        move_list.promotion_moves.count == 0 && move_list.promotion_capture_moves.count == 0
    );
//    prepare_helpers();
    iterate_current_pieces([&move_list, this](std::uint64_t bitboard, PieceType piece_type){
        
        ITERATE_BITBOARD(bitboard, start){
            Lookup lookup;
            if (piece_type == PieceType::pawn){
                lookup = lookup_pawn(current_player, bitboard_to_square(start), calc_composite(), enpassant);
            } else if (piece_type == PieceType::king) {
                lookup = lookup_king(current_player, bitboard_to_square(start), calc_composite(), castle_rights);
            } else {
                lookup = lookup_piece(piece_type, bitboard_to_square(start), calc_composite());
            }
            lookup.mask &= ~current_composite();
            ITERATE_BITBOARD(lookup.mask, end){
                if (lookup.special_mask & end){
                    if (piece_type == PieceType::king){
                        static std::map<std::uint64_t, std::uint64_t> rook_start = {
                            {0b01000000ull, 0b10000000ull}, {0b00000100ull, 0b00000001ull},
                            {0b01000000ull << 56, 0b10000000ull << 56}, {0b00000100ull << 56, 0b00000001ull << 56}
                        };
                        static std::map<std::uint64_t, std::uint64_t> rook_end = {
                            {0b01000000ull, 0b00100000ull}, {0b00000100ull, 0b00001000ull},
                            {0b01000000ull << 56, 0b00100000ull << 56}, {0b00000100ull << 56, 0b00001000ull << 56},
                        };
                        CastleMove castle_move {start, end, rook_start[end], rook_end[end]};
                        move_list.add(castle_move);
                    } else if (piece_type == PieceType::pawn){
                        if (lookup.special_mask & (0xFFull | (0xFFull << 56))){ // PROMOTION
                            if (end & calc_composite()){
                                PieceType captured_type = enemy_piece_at(end);
                                PromotionCaptureMove queen_promotion{start, end, PieceType::queen, captured_type};
                                PromotionCaptureMove rook_promotion{start, end, PieceType::rook, captured_type};
                                PromotionCaptureMove bishop_promotion{start, end, PieceType::bishop, captured_type};
                                PromotionCaptureMove knight_promotion{start, end, PieceType::knight, captured_type};
                                move_list.add(queen_promotion);
                                move_list.add(rook_promotion);
                                move_list.add(knight_promotion);
                                move_list.add(bishop_promotion);
                            } else {
                                PromotionMove queen_promotion{start, end, PieceType::queen};
                                PromotionMove rook_promotion{start, end, PieceType::rook};
                                PromotionMove bishop_promotion{start, end, PieceType::bishop};
                                PromotionMove knight_promotion{start, end, PieceType::knight};
                                move_list.add(queen_promotion);
                                move_list.add(rook_promotion);
                                move_list.add(knight_promotion);
                                move_list.add(bishop_promotion);
                            }
                        } else {
                            EnpassantMove move{start, end, current_player == Player::white ? (end >> 8) : (end << 8)};
                            move_list.add(move);
                        }
                    } else {
                        assert(!"Weird lookup special mask.");
                    }
                } else if (end & calc_composite()){ // this doesn't include enpassant because of the ELSE
                    assert ((end & current_composite()) == 0 && (end & enemy_composite()) != 0);
                    PieceType captured_type = enemy_piece_at(end);
                    assert(captured_type != PieceType::none);
                    CaptureMove move{start, end, piece_type, captured_type};
                    move_list.add(move);
                } else {
                    NormalMove move{start, end, piece_type};
                    move_list.add(move);
                }
            }
        }
    });
}
//This name is terrible
inline void Board::gen_attack_masks(AttackMasks& attack_masks) {
    assert(std::all_of(attack_masks.begin(), attack_masks.end(), [](std::uint64_t mask){
        return mask == 0;
    }));
    for (int square = 0; square < 64; square++){
        std::uint64_t composite = calc_composite();
        std::uint64_t& mask = attack_masks[square];;

        Lookup king_lookup = lookup_king(current_player, square, composite, std::array<bool, 4>{});
        Lookup knight_lookup = lookup_piece(PieceType::knight, square, composite);
        mask |= king_lookup.mask & pieces[PieceType::king];
        mask |= knight_lookup.mask & pieces[PieceType::knight];
        composite &= ~mask;

        std::uint64_t old_mask;
        do {
            old_mask = mask;
            Lookup rook_lookup = lookup_piece(PieceType::rook, square, composite);
            Lookup bishop_lookup = lookup_piece(PieceType::bishop, square, composite);;
            mask |= rook_lookup.mask & pieces[PieceType::rook];
            mask |= bishop_lookup.mask & pieces[PieceType::bishop];
            mask |= (bishop_lookup.mask | rook_lookup.mask) & pieces[PieceType::queen];

            Lookup wpawn_lookup = lookup_pawn_attacks(Player::black, square);
            Lookup bpawn_lookup = lookup_pawn_attacks(Player::white, square);
            mask |= wpawn_lookup.mask & pieces[PieceType::pawn] & composites[Player::white];
            mask |= bpawn_lookup.mask & pieces[PieceType::pawn] & composites[Player::black];

            composite &= ~mask;
        } while (old_mask != mask);
    }
}
inline std::uint64_t Board::calc_composite() const {
    assert((composites[0] & composites[1]) == 0);
    return composites[0] | composites[1];
}

inline PieceType Board::current_piece_at(std::uint64_t at) const {
    assert(bitboard_count_ones(at) == 1);
    PieceType type = PieceType::none;
    iterate_current_pieces([at, &type](std::uint64_t bitboard, PieceType piece_type){
        if (at & bitboard){
            type = piece_type;
        }
    });
    return type;
}
inline PieceType Board::enemy_piece_at(std::uint64_t at) const {
    assert(bitboard_count_ones(at) == 1);
    PieceType type = PieceType::none;
    iterate_enemy_pieces([at, &type](std::uint64_t bitboard, PieceType piece_type){
        if (at & bitboard){
            type = piece_type;
        }
    });
    return type;
}

inline std::uint64_t Board::calc_check_mask() const {
    std::uint64_t mask = 0;

    iterate_enemy_pieces([&mask, composite = calc_composite(), enemy_player = enemy_player](uint64_t bitboard, PieceType piece_type){
        if (piece_type == PieceType::pawn){
            ITERATE_BITBOARD(bitboard, ls1b){
                int square = bitboard_to_square(ls1b);
                mask |= lookup_pawn_attacks(enemy_player, square).mask;
            }
        } else if (piece_type == PieceType::king){
            ITERATE_BITBOARD(bitboard, ls1b){
                int square = bitboard_to_square(ls1b);
                // no castle rights coz not needed to check
                mask |= lookup_king(enemy_player, square, composite, std::array<bool, 4>{}).mask; 
            }
        } else {
            ITERATE_BITBOARD(bitboard, ls1b){
                int square = bitboard_to_square(ls1b);
                mask |= lookup_piece(piece_type, square, composite).mask;
            }
        }
    });
    return mask;
}

inline int Board::get_fullmove_counter() const {
    return ply / 2 + 1;
}

inline const ZobristNumbers ZobristNumbers::random(){
    ZobristNumbers numbers;
    //static std::random_device rd;
    static std::mt19937 mt(112432897);
    static std::uniform_int_distribution<unsigned long long> dis(0, std::numeric_limits<unsigned long long>::max());
    for (std::array<std::uint64_t, 64>& array : numbers.pieces){
        for (std::uint64_t& number : array){
            number = dis(mt);
        }
    }
    numbers.is_black_turn = dis(mt);
    for (std::uint64_t& castle : numbers.castles){
        castle = dis(mt);
    }
    for (std::uint64_t& enpassant_files : numbers.enpassant_files){
        enpassant_files = dis(mt);
    }
    return numbers;
}

