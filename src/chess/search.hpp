#pragma once
#include "bitboard.hpp"
#include "board.hpp"
#include "chess/pieces.hpp"
#include "debug.hpp"
#include "eval.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <cstdint>
#include <type_traits>
#include <variant>
#include <vector>
#include <optional>

#define EVAL_MAX 100000
#define EVAL_MATE 10000
#define ZOBRIST_BITS 26
constexpr std::uint64_t TABLE_SIZE = (1ull << ZOBRIST_BITS);
#define HASH_TO_KEY(hash) (hash & (TABLE_SIZE - 1))


#define COMPRESSED_MOVE_TYPE_NORMAL 0
#define COMPRESSED_MOVE_TYPE_CAPTURE 1
#define COMPRESSED_MOVE_TYPE_CASTLE 2
#define COMPRESSED_MOVE_TYPE_ENPASSANT 3
#define COMPRESSED_MOVE_TYPE_PROMOTION 4
#define COMPRESSED_MOVE_TYPE_PROMOTION_CAPTURE 5

#define COMPRESSED_MOVE_TYPE_OFFSET 0
#define COMPRESSED_START_OFFSET 3
#define COMPRESSED_END_OFFSET 9
#define COMPRESSED_PIECE_TYPE_OFFSET 15
#define COMPRESSED_CAPTURED_TYPE_OFFSET 18
#define COMPRESSED_ROOK_START_OFFSET 15
#define COMPRESSED_ROOK_END_OFFSET 21
#define COMPRESSED_ENPASSANT_CAPTURE_OFFSET 15
#define COMPRESSED_PROMOTION_TYPE_OFFSET 15
#define COMPRESSED_PROMOTION_CAPTURED_TYPE_OFFSET 18
struct CompressedMove {
    std::uint32_t move_data;
    template <typename move_type>
    void compress(move_type move){
        move_data = 0;
        if constexpr (std::is_same_v<move_type, NormalMove>) {
            move_data |= COMPRESSED_MOVE_TYPE_NORMAL << COMPRESSED_MOVE_TYPE_OFFSET;     
            move_data |= bitboard_to_square(move.start) << COMPRESSED_START_OFFSET; 
            move_data |= bitboard_to_square(move.end) << COMPRESSED_END_OFFSET; 
            move_data |= static_cast<std::uint8_t>(move.piece_type) << COMPRESSED_PIECE_TYPE_OFFSET; 
        } else if constexpr (std::is_same_v<move_type, CaptureMove>) {
            move_data |= COMPRESSED_MOVE_TYPE_CAPTURE << COMPRESSED_MOVE_TYPE_OFFSET;
            move_data |= bitboard_to_square(move.start) << COMPRESSED_START_OFFSET; 
            move_data |= bitboard_to_square(move.end) << COMPRESSED_END_OFFSET; 
            move_data |= static_cast<std::uint8_t>(move.piece_type) << COMPRESSED_PIECE_TYPE_OFFSET; 
            move_data |= static_cast<std::uint8_t>(move.captured_type) << COMPRESSED_CAPTURED_TYPE_OFFSET; 
        } else if constexpr (std::is_same_v<move_type, CastleMove>) {
            move_data |= COMPRESSED_MOVE_TYPE_CASTLE << COMPRESSED_MOVE_TYPE_OFFSET;
            move_data |= bitboard_to_square(move.start) << COMPRESSED_START_OFFSET; 
            move_data |= bitboard_to_square(move.end) << COMPRESSED_END_OFFSET; 
            move_data |= bitboard_to_square(move.rook_start) << COMPRESSED_ROOK_START_OFFSET; 
            move_data |= bitboard_to_square(move.rook_end) << COMPRESSED_ROOK_END_OFFSET; 
        } else if constexpr (std::is_same_v<move_type, EnpassantMove>) {
            move_data |= COMPRESSED_MOVE_TYPE_ENPASSANT << COMPRESSED_MOVE_TYPE_OFFSET;
            move_data |= bitboard_to_square(move.start) << COMPRESSED_START_OFFSET; 
            move_data |= bitboard_to_square(move.end) << COMPRESSED_END_OFFSET; 
            move_data |= bitboard_to_square(move.capture) << COMPRESSED_ENPASSANT_CAPTURE_OFFSET; 
        } else if constexpr (std::is_same_v<move_type, PromotionMove>) {
            move_data |= COMPRESSED_MOVE_TYPE_PROMOTION << COMPRESSED_MOVE_TYPE_OFFSET;
            move_data |= bitboard_to_square(move.start) << COMPRESSED_START_OFFSET; 
            move_data |= bitboard_to_square(move.end) << COMPRESSED_END_OFFSET; 
            move_data |= static_cast<std::uint8_t>(move.promotion_type) << COMPRESSED_PROMOTION_TYPE_OFFSET;
        } else if constexpr (std::is_same_v<move_type, PromotionCaptureMove>) {
            move_data |= COMPRESSED_MOVE_TYPE_PROMOTION_CAPTURE << COMPRESSED_MOVE_TYPE_OFFSET;
            move_data |= bitboard_to_square(move.start) << COMPRESSED_START_OFFSET; 
            move_data |= bitboard_to_square(move.end) << COMPRESSED_END_OFFSET; 
            move_data |= static_cast<std::uint8_t>(move.promotion_type) << COMPRESSED_PROMOTION_TYPE_OFFSET;
            move_data |= static_cast<std::uint8_t>(move.captured_type) << COMPRESSED_PROMOTION_CAPTURED_TYPE_OFFSET;
        }
    }
    void compress(MoveAny move){
        std::visit([this](auto&& move){
            compress(move);
        }, move);
    }
    MoveAny decompress(){
        int move_type = (move_data >> COMPRESSED_MOVE_TYPE_OFFSET) & 0b111;
        if (move_type == COMPRESSED_MOVE_TYPE_NORMAL) {
            NormalMove move;
            move.start = square_to_bitboard((move_data >> COMPRESSED_START_OFFSET) & 0b111111);
            move.end = square_to_bitboard((move_data >> COMPRESSED_END_OFFSET) & 0b111111);
            move.piece_type = static_cast<PieceType>((move_data >> COMPRESSED_PIECE_TYPE_OFFSET) & 0b111);
            return move;
        } else if (move_type == COMPRESSED_MOVE_TYPE_CAPTURE) {
            CaptureMove move;
            move.start = square_to_bitboard((move_data >> COMPRESSED_START_OFFSET) & 0b111111);
            move.end = square_to_bitboard((move_data >> COMPRESSED_END_OFFSET) & 0b111111);
            move.piece_type = static_cast<PieceType>((move_data >> COMPRESSED_PIECE_TYPE_OFFSET) & 0b111);
            move.captured_type = static_cast<PieceType>((move_data >> COMPRESSED_CAPTURED_TYPE_OFFSET) & 0b111);
            return move;
        } else if (move_type == COMPRESSED_MOVE_TYPE_CASTLE) {
            CastleMove move;
            move.start = square_to_bitboard((move_data >> COMPRESSED_START_OFFSET) & 0b111111);
            move.end = square_to_bitboard((move_data >> COMPRESSED_END_OFFSET) & 0b111111);
            move.rook_start = square_to_bitboard((move_data >> COMPRESSED_ROOK_START_OFFSET) & 0b111111);
            move.rook_end = square_to_bitboard((move_data >> COMPRESSED_ROOK_END_OFFSET) & 0b111111);
            return move;
        } else if (move_type == COMPRESSED_MOVE_TYPE_ENPASSANT) {
            EnpassantMove move;
            move.start = square_to_bitboard((move_data >> COMPRESSED_START_OFFSET) & 0b111111);
            move.end = square_to_bitboard((move_data >> COMPRESSED_END_OFFSET) & 0b111111);
            move.capture = square_to_bitboard((move_data >> COMPRESSED_ENPASSANT_CAPTURE_OFFSET) & 0b111111);
            return move;
        } else if (move_type == COMPRESSED_MOVE_TYPE_PROMOTION) {
            PromotionMove move;
            move.start = square_to_bitboard((move_data >> COMPRESSED_START_OFFSET) & 0b111111);
            move.end = square_to_bitboard((move_data >> COMPRESSED_END_OFFSET) & 0b111111);
            move.promotion_type = static_cast<PieceType>((move_data >> COMPRESSED_PROMOTION_TYPE_OFFSET) & 0b111);
            return move;
        } else if (move_type == COMPRESSED_MOVE_TYPE_PROMOTION_CAPTURE) {
            PromotionCaptureMove move;
            move.start = square_to_bitboard((move_data >> COMPRESSED_START_OFFSET) & 0b111111);
            move.end = square_to_bitboard((move_data >> COMPRESSED_END_OFFSET) & 0b111111);
            move.promotion_type = static_cast<PieceType>((move_data >> COMPRESSED_PROMOTION_TYPE_OFFSET) & 0b111);
            move.captured_type = static_cast<PieceType>((move_data >> COMPRESSED_PROMOTION_CAPTURED_TYPE_OFFSET) & 0b111);
            return move;
        } 
        assert(!"Wrong move type in compressed move. Shoudln't be here!");
        return MoveAny();
    }
};
struct TranspositionEntryData {
    std::int16_t eval;
    std::uint8_t depth;
    enum Type : std::uint8_t {EXACT, LOWERBOUND, UPPERBOUND} type;
    CompressedMove best_move;

    std::uint64_t sign_hash(std::uint64_t hash){
        return hash ^ *(reinterpret_cast<std::uint64_t*>(this));
    }
    static TranspositionEntryData create(int eval, int depth, TranspositionEntryData::Type type, MoveAny best_move){
        TranspositionEntryData new_data;
        new_data.eval = eval;
        new_data.depth = depth;
        new_data.type = type;
        new_data.best_move.compress(best_move);
        assert(new_data.eval == eval && new_data.depth == depth); //Assuring nothing is lost
        return new_data;
    }
};
struct TranspositionEntryValid {
    std::uint64_t hash;
    TranspositionEntryData data;
};
struct TranspositionEntry {
    std::atomic<std::uint64_t> xored_hash;
    std::atomic<TranspositionEntryData> data;

    void store (std::uint64_t hash, TranspositionEntryData data){
        assert(xored_hash.is_always_lock_free && this->data.is_always_lock_free);
        xored_hash = data.sign_hash(hash);
        this->data.store(data);
    }
    std::optional<TranspositionEntryValid> get_entry_valid(std::uint64_t hash){
        // Explanation behind this:
        // At first attempt, it might fail due to a partial read;
        // After max attempts, if it fails, it's likely due to a collision, then return nothing.
        int max_attempts = 10;
        int attempt_count = 0;
        while (attempt_count < max_attempts){
            attempt_count++;
            std::uint64_t xored_hash_loaded = xored_hash.load(std::memory_order_relaxed);
            TranspositionEntryData data_loaded = data.load(std::memory_order_relaxed);
            std::uint64_t hash_loaded = data_loaded.sign_hash(xored_hash_loaded);
            if (hash_loaded == hash){
                return TranspositionEntryValid(hash_loaded, data_loaded);
            }
        }
        return std::nullopt;
    }
    bool is_empty(){
        return xored_hash.load(std::memory_order_relaxed) == 0;
    }
};

struct TranspositionTable {
private:
    std::vector<TranspositionEntry> table;
    std::vector<Spinlock> spinlocks;
    // This hopes that two moves with the same key will not be searched at the same time..; No idea what this means.
public:
    TranspositionTable() 
    : table(std::vector<TranspositionEntry>(TABLE_SIZE)),
      spinlocks(std::vector<Spinlock>(TABLE_SIZE)) {}
    void store_if_not_stopped(std::uint64_t hash, TranspositionEntryData data, std::atomic<bool> &stop){ // play with later
        if (stop.load()){
            return;
        }
        int index = HASH_TO_KEY(hash); 
        SpinlockGuard sg(spinlocks[index]);
        TranspositionEntry &entry = table[index];
        if (entry.is_empty()){
            entry.store(hash, data);
        } else {
            // Since I'm writing, I took the lock and the read can't be partial.
            TranspositionEntryData prev_data = entry.data.load();
            if (prev_data.depth <= data.depth){ // This replaces entries of equal depth allowing new entries later.
                entry.store(hash, data);
            }
        }
    }
    std::optional<TranspositionEntryData> get_at_min_depth(std::uint64_t hash, int depth){
        assert(depth >= 0);
        int index = HASH_TO_KEY(hash);
        std::optional<TranspositionEntryValid> entry = table[index].get_entry_valid(hash);
        if (entry && entry->data.depth >= depth){
            return entry->data;
        }
        return std::nullopt;
    }
    void clear(){
        for (TranspositionEntry &entry : table){
            entry.xored_hash.store(0ull);
            entry.data.store(TranspositionEntryData());
        }
    }
};
/*struct ParallelSearchEntry {
    std::uint64_t hash;
    int thread_count;
};*/
struct ParallelSearchTable {
    //All of this is thread safe because ParallelSearchList methods are thread safe.
    std::vector<std::atomic<int>> table;
    ParallelSearchTable() : table(std::vector<std::atomic<int>>(1ull << ZOBRIST_BITS)) {}
    void start_searching(std::uint64_t hash){
        int index = hash >> (64 - ZOBRIST_BITS); 
        table[index]++;
    }
    void finish_searching(std::uint64_t hash){
        int index = hash >> (64 - ZOBRIST_BITS); 
        table[index]--;
    }
    bool is_being_searched(std::uint64_t hash){
        int index = hash >> (64 - ZOBRIST_BITS); 
        return table[index].load() > 0;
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


static inline float see(const Board& board, std::uint64_t start, std::uint64_t end, const AttackMasks& attack_masks) {
    assert((board.get_composites()[board.get_current_player()] & (start)) != 0L);
    assert((board.get_composites()[board.get_enemy_player()] & (end)) != 0L);

    std::uint64_t attack_mask = attack_masks[bitboard_to_square(end)];
    float max_eval = -EVAL_MAX;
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
template <typename EvalFuncType>
static inline SearchResult qsearch(Board& board, EvalFuncType eval_func, int& node_count, float alpha, float beta){
    node_count++;
    if (board.three_fold_repetition() || board.halfmove50()){
        return SearchResult(0, MoveAny());
    }

    MoveList move_list;
    board.gen_move_list(move_list);

    float stand_pat = eval_func(board);
    MoveAny best_move;
    float best_eval = stand_pat;
    alpha = std::max(best_eval, alpha);
    bool fail_high = false;
    auto process_move = [&](auto&& move) {
        if(board.make_move(move)){
            float eval = -qsearch(board, eval_func, node_count, -beta, -alpha).eval;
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
        float see_res = see(board, move.start, move.end, attack_masks);
        float delta = alpha - (stand_pat + see_res);
        if (delta <= 200 && see_res >= 0){
            process_move(move);
        }
    }
    return SearchResult(best_eval, best_move);
}
template <typename EvalFuncType>
static inline SearchResult search (
    Board& board,
    EvalFuncType eval_func,
    TranspositionTable &transposition_table,
    ParallelSearchTable &parallel_search_table,
    PVTable& old_pv, PVTable& new_pv,
    int depth, int& node_count,
    std::atomic<bool> &stop,
    int ply = 0, 
    float alpha = -EVAL_MAX, float beta = EVAL_MAX, bool nmp = false
){
    if (stop.load(std::memory_order_relaxed) || board.three_fold_repetition() || board.halfmove50()){
        return SearchResult(0, MoveAny());
    }
    node_count++;
    // What I'm gonna do with this, I have no idea....
    //static DynamicStack<DefaultCtrPointer<MoveList>> move_lists;
    /*MoveList &move_list = move_lists[max_depth - depth].get();
    move_list.clear();*/
    MoveAny pv_move = old_pv.get_if_legal(ply, board.get_hash());
    MoveAny tt_move;
    std::optional<TranspositionEntryData> tt = transposition_table.get_at_min_depth(board.get_hash(), depth);
    if (tt) {
        if (tt->type == TranspositionEntryData::EXACT){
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
                
            }, tt->best_move.decompress());
            if (!is_draw){
                return SearchResult(tt->eval, tt->best_move.decompress());
            }
        } else if (tt->type == TranspositionEntryData::LOWERBOUND || tt->type == TranspositionEntryData::UPPERBOUND){
            if (tt->eval >= beta){
                return SearchResult(tt->eval, tt->best_move.decompress());
            } else {
                tt_move = tt->best_move.decompress();
            }
        } 
    } 

    //Null move pruning
    //Not sure if I should allow it twice or not, but for now not.
    bool potential_zugzwang =
        board.get_pieces()[PieceType::queen] == 0ull &&
        board.get_pieces()[PieceType::rook] == 0ull &&
        board.get_pieces()[PieceType::bishop] == 0ull &&
        board.get_pieces()[PieceType::knight] == 0ull;
    if (!board.is_in_check() && beta != EVAL_MAX && depth > 2 && !nmp && !potential_zugzwang){
        board.make_nullmove();
        //PVTable dummy_new(depth - 2); // When i fix pvs maybe this should be brought back... idk!
        float eval = -search(board, eval_func, transposition_table, parallel_search_table, old_pv, new_pv,
            depth - 2, node_count, stop, ply + 1, -beta, -beta + 1, true).eval;
        // PLYYYYYYYYYYYYYYY!
        board.unmake_nullmove();
        if (eval > beta){
            return SearchResult(eval, MoveAny());
        }
    }

    bool is_white = board.get_current_player() == Player::white;
    MoveList move_list;
    board.gen_move_list(move_list);
    
    // Starting a quiescence search if the position is not quiet yet.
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
            return SearchResult(eval_func(board), MoveAny());
        } else {
            return qsearch(board, eval_func, node_count, alpha, beta);
        }
    }

    std::uint64_t hash = board.get_hash();
    bool has_legal_move = false;

    MoveAny best_move;
    float best_eval = -EVAL_MAX;
    bool fail_high = false;

    bool eldest_analyzed = false;
    StaticList<MoveAny, 50> deferred_moves{};

    constexpr static int lmr_limit = 3;
    int move_count = 0;
    auto process_move = [&](auto&& move, bool deferred = false) {
        if (board.make_move(move)){
            if (eldest_analyzed && parallel_search_table.is_being_searched(board.get_hash()) && !deferred){
                deferred_moves.add(move);
                board.unmake_move(move);
                return;
            }
            parallel_search_table.start_searching(board.get_hash());
            has_legal_move = true;

            bool late_move = move_count > lmr_limit && depth >= 2;
            if (late_move){
                float eval = -search(board, eval_func, transposition_table, parallel_search_table, 
                    old_pv, new_pv, depth - 2,
                    node_count, stop, ply + 1, -(alpha + 1), -alpha).eval;
                if (eval > alpha){
                    late_move = false;
                }
            }
            if (!late_move){
                float eval = -search(board, eval_func, transposition_table, parallel_search_table,
                    old_pv, new_pv, depth - 1,
                    node_count, stop, ply + 1, -beta, -alpha).eval;
                if (eval > best_eval){
                    best_eval = eval;
                    best_move = move;
                }
                alpha = std::max(alpha, best_eval);
                if (beta <= alpha){
                    TranspositionEntryData::Type type = 
                        is_white ? TranspositionEntryData::LOWERBOUND : TranspositionEntryData::UPPERBOUND;
                    transposition_table.store_if_not_stopped(
                        hash, TranspositionEntryData::create(best_eval, depth, type, best_move), stop);
                    fail_high = true;
                }
            }
            parallel_search_table.finish_searching(board.get_hash());
            eldest_analyzed = true;
            move_count++;
        }
        board.unmake_move(move);
    };

    auto moveany_visitor = [&](auto&& move) { 
        using type = std::decay_t<decltype(move)>;
        if constexpr (!std::is_same_v<type, std::monostate>){
            process_move(move);
        }
    };
    std::visit(moveany_visitor, pv_move);
    std::visit(moveany_visitor, tt_move);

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
    auto deferred_visitor = [&](auto&& move) { 
        using type = std::decay_t<decltype(move)>;
        if constexpr (!std::is_same_v<type, std::monostate>){
            process_move(move, true);
        }
    };
    for (const MoveAny& moveany : deferred_moves){
        if (fail_high) break;
        std::visit(deferred_visitor, moveany);
    }

    if (!fail_high){ 
        if (!has_legal_move){ 
            if (board.is_in_check()){
                return SearchResult(-EVAL_MATE, MoveAny());
            } else {
                return SearchResult(0, MoveAny());
            }
        } 
        if (depth >= 0) {
            new_pv.set_best(depth, best_move, board.get_hash());
            transposition_table.store_if_not_stopped(
                hash,
                TranspositionEntryData::create(best_eval, depth, TranspositionEntryData::EXACT, best_move),
                stop
            );
        }
    }
    return SearchResult(best_eval, best_move);
}