#pragma once
#include "bitboard.hpp"
#include "board.hpp"
#include "chess/pieces.hpp"
#include "debug.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <tuple>
#include <type_traits>
#include <variant>
#include <vector>
#include <optional>

#define ZOBRIST_BITS 25
struct TranspositionEntry {
    std::uint64_t hash;
    int depth;
    float eval;
    enum Type {EXACT, LOWERBOUND, UPPERBOUND} type;
    MoveAny best_move;
};
struct TranspositionTable {
    std::vector<TranspositionEntry> table;
    TranspositionTable() : table(std::vector<TranspositionEntry>(1ull << ZOBRIST_BITS)){}
    void store(TranspositionEntry entry){ // play with later
        int index = entry.hash >> (64 - ZOBRIST_BITS); 
        if (table[index].hash == 0){
            table[index] = entry;
        }
        if(entry.depth > table[index].depth){
            table[index] = entry;
        }
    }
    std::optional<TranspositionEntry> get(std::uint64_t hash, int depth){
        assert(depth >= 0);
        int index = hash >> (64 - ZOBRIST_BITS);
        if (table[index].hash == hash && table[index].depth >= depth){
            return table[index];
        }
        return std::nullopt;
    }
};

struct PVEntry {
    MoveAny move;  
    std::uint64_t position_hash;
};
struct PVTable {
private:
    std::array<std::array<PVEntry, 100>, 100> table; // should maybe use dynamic memory idk ...
    int size;
public:
    PVTable(int size) : size(size) {}
    void set_best(int depth, MoveAny move, std::uint64_t position_hash){
        table[size - depth][size - depth] = PVEntry(move, position_hash);
        // Should arguably fix this to use iterators instaed of arrays.
        std::copy(&table[size - depth + 1][size - depth + 1], &table[size - depth + 1][size], 
            &table[size - depth][size - depth + 1]);
    }
    MoveAny get_if_legal(int ply, std::uint64_t position_hash){
        PVEntry entry = table[0][ply];
        if (entry.position_hash == position_hash){
            return entry.move;
        }
        return MoveAny();
    }
    const std::array<std::array<PVEntry, 100>, 100>& get_table() const {
        return table;
    }
    int get_size() const {
        return size;
    }
};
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
static inline std::tuple<float, float> eval_pieces(const Board& board){
    
    float white = 0;
    float black = 0;
    const static std::array<float, 64> king_table{
        -30,-40,-40,-50,-50,-40,-40,-30,
        -30,-40,-40,-50,-50,-40,-40,-30,
        -30,-40,-40,-50,-50,-40,-40,-30,
        -30,-40,-40,-50,-50,-40,-40,-30,
        -20,-30,-30,-40,-40,-30,-30,-20,
        -10,-20,-20,-20,-20,-20,-20,-10,
        20, 20,  0,  0,  0,  0, 20, 20,
        20, 30, 10,  0,  0, 10, 30, 20
    };
    const static std::array<float, 64> queen_table{
        -20,-10,-10, -5, -5,-10,-10,-20,
        -10,  0,  0,  0,  0,  0,  0,-10,
        -10,  0,  5,  5,  5,  5,  0,-10,
        -5,  0,  5,  5,  5,  5,  0, -5,
        0,  0,  5,  5,  5,  5,  0, -5,
        -10,  5,  5,  5,  5,  5,  0,-10,
        -10,  0,  5,  0,  0,  0,  0,-10,
        -20,-10,-10, -5, -5,-10,-10,-20
    };
    const static std::array<float, 64> bishop_table{ 
        -20,-10,-10,-10,-10,-10,-10,-20,
        -10,  0,  0,  0,  0,  0,  0,-10,
        -10,  0,  5, 10, 10,  5,  0,-10,
        -10,  5,  5, 10, 10,  5,  5,-10,
        -10,  0, 10, 10, 10, 10,  0,-10,
        -10, 10, 10, 10, 10, 10, 10,-10,
        -10,  5,  0,  0,  0,  0,  5,-10,
        -20,-10,-10,-10,-10,-10,-10,-20,
    };
    const static std::array<float, 64> knight_table{
        -50,-40,-30,-30,-30,-30,-40,-50,
        -40,-20,  0,  0,  0,  0,-20,-40,
        -30,  0, 10, 15, 15, 10,  0,-30,
        -30,  5, 15, 20, 20, 15,  5,-30,
        -30,  0, 15, 20, 20, 15,  0,-30,
        -30,  5, 10, 15, 15, 10,  5,-30,
        -40,-20,  0,  5,  5,  0,-20,-40,
        -50,-40,-30,-30,-30,-30,-40,-50,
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
        king_table, queen_table, bishop_table, knight_table, rook_table, pawn_table
    }};
    const static std::array<std::array<float, 64>, 6> white_tables{{
        mirror_table(king_table), mirror_table(queen_table), mirror_table(bishop_table),
        mirror_table(knight_table), mirror_table(rook_table), mirror_table(pawn_table)
    }};
    board.iterate_white_pieces([&white](std::uint64_t bitboard, PieceType piece_type){
        white += bitboard_count_ones(bitboard) * piece_values[piece_type];
        ITERATE_BITBOARD(bitboard, ls1b){
            white += white_tables[piece_type][bitboard_to_square(ls1b)];
        }
    });
    board.iterate_black_pieces([&black](std::uint64_t bitboard, PieceType piece_type){
        black += bitboard_count_ones(bitboard) * piece_values[piece_type];
        ITERATE_BITBOARD(bitboard, ls1b){
            black += black_tables[piece_type][bitboard_to_square(ls1b)];
        }
    });
    return std::make_tuple(white, black);
}


static inline float evaluate(const Board& board){
    auto [wmat, bmat] = eval_pieces(board);
    float eval = wmat - bmat;
    return board.get_current_player() == Player::white ? eval : -eval;
}

static inline float see(const Board& board, std::uint64_t start, std::uint64_t end, const AttackMasks& attack_masks) {
    assert((board.get_composites()[board.get_current_player()] & (start)) != 0L);
    assert((board.get_composites()[board.get_enemy_player()] & (end)) != 0L);

    std::uint64_t attack_mask = attack_masks[bitboard_to_square(end)];
    float max_eval = -10000;
    PieceType captured_type = board.enemy_piece_at((end));
    PieceType capturer_type = board.current_piece_at((start));
    float eval = piece_values[captured_type];

    Player curr_player = board.get_current_player();
    Player enemy_player = board.get_enemy_player();
    PieceType curr_type = PieceType::pawn;
    PieceType enemy_type = PieceType::pawn;

    auto find_lowest = [&board, &attack_mask](Player player, PieceType& type_ref){
        for (;
            type_ref >= PieceType::king && 
            (board.get_composites()[player] & board.get_pieces()[type_ref] & attack_mask) == 0;
            type_ref = static_cast<PieceType>(type_ref - 1))
            ;
        if (type_ref >= PieceType::king){
            attack_mask &= ~(board.get_composites()[player] & board.get_pieces()[type_ref] & attack_mask);
        }
    };
    find_lowest(enemy_player, enemy_type);
    if (enemy_type < PieceType::king){
        return eval;
    } else {
        eval -= piece_values[capturer_type];
        max_eval = std::max(max_eval, eval);
    }
    while(true){
        find_lowest(curr_player, curr_type);
        if (curr_type >= PieceType::king){
            eval += piece_values[enemy_type];
        } else {
            break;
        }
        find_lowest(enemy_player, enemy_type);
        if (enemy_type >= PieceType::king){
            eval -= piece_values[curr_type];
            max_eval = std::max(max_eval, eval);
        } else {
            max_eval = std::max(max_eval, eval);
            break;
        }
    }
    return max_eval;
}

static inline bool mvv_lva (CaptureMove& move1, const CaptureMove& move2){
    int value1 = piece_values[move1.captured_type] * 16 - piece_values[move1.piece_type];
    int value2 = piece_values[move2.captured_type] * 16 - piece_values[move2.piece_type];
    return value1 > value2;
}
struct SearchResult {
    float eval;
    MoveAny move;
};
static inline SearchResult qsearch(Board& board, int& node_count, float alpha, float beta){
    node_count++;
    if (board.three_fold_repetition() || board.halfmove50()){
        return SearchResult(0, MoveAny());
    }

    MoveList move_list;
    board.gen_move_list(move_list);

    MoveAny best_move;
    float best_eval = evaluate(board);
    alpha = std::max(best_eval, alpha);
    bool fail_high = false;
    auto process_move = [&](auto&& move) {
        if(board.make_move(move)){
            float eval = -qsearch(board, node_count, -beta, -alpha).eval;
            if (eval > best_eval){
                best_eval = eval;
                best_move = move;
            }
            alpha = std::max(alpha, best_eval);
            if (beta <= alpha){
                fail_high = true;
            }
        }
        board.unmake_move(move);
    };
    for (const PromotionCaptureMove& move : move_list.promotion_capture_moves){
        if (fail_high) break;
        process_move(move);
    }
    for (const PromotionMove& move : move_list.promotion_moves){
        if (fail_high) break;
        process_move(move);
    }
    AttackMasks attack_masks{};
    board.gen_attack_masks(attack_masks);
    std::sort(move_list.capture_moves.begin(), move_list.capture_moves.end(), mvv_lva);
    for (const CaptureMove& move : move_list.capture_moves){
        if (fail_high) break;
        if (see(board, move.start, move.end, attack_masks) >= 0){
            process_move(move);
        }
    }
    return SearchResult(best_eval, best_move);
}

static inline SearchResult search(TranspositionTable &transposition_table, PVTable& old_pv, PVTable& new_pv,
Board& board, int depth, int& node_count, int ply = 0, float alpha = -100000, float beta = 100000, bool nmp = false){
    node_count++;
    if (board.three_fold_repetition() || board.halfmove50()){
        return SearchResult(0, MoveAny());
    }
    // What I'm gonna do with this, I have no idea....
    //static DynamicStack<DefaultCtrPointer<MoveList>> move_lists;
    /*MoveList &move_list = move_lists[max_depth - depth].get();
    move_list.clear();*/
    MoveAny pv_move = old_pv.get_if_legal(ply, board.get_hash());
    MoveAny tt_move;
    std::optional<TranspositionEntry> tt = transposition_table.get(board.get_hash(), depth);
    if (tt) {
        if (tt->type == TranspositionEntry::EXACT){
            // Written to avoid draws by checking transposition table and missing repetition or 50moverule.
            // This is questionable, maybe there's a better way. Searching 2 depth deep to find draw
            bool is_draw = false;
            std::visit([&board, &is_draw](auto&& move){
                if constexpr (!std::is_same_v<typeof(move), std::monostate>) {
                    if (board.make_move(move)){
                        if (board.three_fold_repetition() || board.halfmove50()){
                            is_draw = true;
                        } else { 
                            MoveList move_list;
                            board.gen_move_list(move_list);
                            for (NormalMove move : move_list.normal_moves){
                                if (board.make_move(move)){
                                    if (board.three_fold_repetition() || board.halfmove50()){
                                        is_draw = true;
                                    }
                                }
                                board.unmake_move(move);
                                if (is_draw){
                                    break;
                                }
                            }
                        }
                    } else {
                        debug_print_illegal_move(board, move);
                    }
                    board.unmake_move(move);   
                }
                
            }, tt->best_move);
            if (!is_draw){
                return SearchResult(tt->eval, tt->best_move);
            }
        } else if (tt->type == TranspositionEntry::LOWERBOUND || tt->type == TranspositionEntry::UPPERBOUND){
            if (tt->eval >= beta){
                return SearchResult(tt->eval, tt->best_move);
            }
        } else {
            tt_move = tt->best_move;
        }
    } 


    //Null move pruning
    //Not sure if I should allow it twice or not, but for now not.
    bool potential_zugzwang =
        board.get_pieces()[PieceType::queen] == 0ull &&
        board.get_pieces()[PieceType::rook] == 0ull &&
        board.get_pieces()[PieceType::bishop] == 0ull &&
        board.get_pieces()[PieceType::knight] == 0ull;
    if (!board.is_in_check() && beta != 100000 && depth > 2 && !nmp && !potential_zugzwang){
        board.make_nullmove();
        PVTable dummy{50}; 
        PVTable dummy2{50}; 
        float eval = -search(transposition_table, old_pv, new_pv,
            board, depth - 2, node_count, ply + 1, -beta, -beta + 1, true).eval;
        board.unmake_nullmove();
        if (eval >= beta){
            return SearchResult(eval, MoveAny());
        }
    }

    bool is_white = board.get_current_player() == Player::white;
    MoveList move_list;
    board.gen_move_list(move_list);
    

    if (depth == 0){
        bool quiet = true;
        auto check_quiet = [&quiet, &board](auto&& move){
            if (board.make_move(move)){
                quiet = false;
            }
            board.unmake_move(move);
        };
        for (const PromotionCaptureMove& move : move_list.promotion_capture_moves){
            if (!quiet) break; 
            check_quiet(move);
        }
        for (const PromotionMove& move : move_list.promotion_moves){
            if (!quiet) break; 
            check_quiet(move);
        }
        for (const CaptureMove& move : move_list.capture_moves){
            if (!quiet) break; 
            check_quiet(move);
        }
        if (quiet) {
            return SearchResult(evaluate(board), MoveAny());
        } else {
            return qsearch(board, node_count, alpha, beta);
        }
    }

    std::uint64_t hash = board.get_hash();
    bool has_legal_move = false;

    MoveAny best_move;
    float best_eval = -100000;

    bool fail_high = false;
    auto process_move = [&](auto&& move) {
        if(board.make_move(move)){
            has_legal_move = true;
            float eval = -search(transposition_table, old_pv, new_pv, board, depth - 1,
                node_count, ply + 1, -beta, -alpha).eval;
            if (eval > best_eval){
                best_eval = eval;
                best_move = move;
            }
            alpha = std::max(alpha, best_eval);
            if (beta <= alpha){
                TranspositionEntry::Type type = is_white ? TranspositionEntry::LOWERBOUND : TranspositionEntry::UPPERBOUND;
                transposition_table.store(
                    TranspositionEntry(hash, depth, best_eval, type, best_move));
                fail_high = true;
            }
        }
        board.unmake_move(move);
    };

    auto visit = [&](auto&& move) { 
        using type = std::decay_t<decltype(move)>;
        if constexpr (!std::is_same_v<type, std::monostate>){
            process_move(move);
        }
    };
    std::visit(visit, pv_move);
    std::visit(visit, tt_move);

    for (const PromotionCaptureMove& move : move_list.promotion_capture_moves) {
        if (fail_high) break;
        process_move(move);
    }
    for (const PromotionMove& move : move_list.promotion_moves) {
        if (fail_high) break;
        process_move(move);
    } 
    std::sort(move_list.capture_moves.begin(), move_list.capture_moves.end(), mvv_lva);
    for (const CaptureMove& move : move_list.capture_moves) {
        if (fail_high) break;
        process_move(move);
    }
    for (const CastleMove& move : move_list.castle_moves) {
        if (fail_high) break;
        process_move(move);
    } 
    for (const EnpassantMove& move : move_list.enpassant_moves) {
        if (fail_high) break;
        process_move(move);
    } 
    for (const NormalMove& move : move_list.normal_moves) {
        if (fail_high) break;
        process_move(move);
    } 

    if (!fail_high){ 
        if (!has_legal_move){ 
            if (board.is_in_check()){
                return SearchResult(-10000, MoveAny());
            } else {
                return SearchResult(0, MoveAny());
            }
        } 
        if (depth >= 0) {
            new_pv.set_best(depth, best_move, board.get_hash());
            transposition_table.store(
                TranspositionEntry(hash, depth, best_eval, TranspositionEntry::EXACT, best_move));
        }
    }
    return SearchResult(best_eval, best_move);
}
