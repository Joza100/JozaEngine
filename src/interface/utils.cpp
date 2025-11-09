#include "chess/bitboard.hpp"
#include "chess/pieces.hpp"
#include "chess/board.hpp"
#include "chess/search.hpp"
#include "utils.hpp"
#include <algorithm>
#include <iostream>
#include <cassert>
#include <string>
#include <map>
#include <sstream>
#include <type_traits>
#include <variant>

char file_notation(int square){
    return (char)(file_from_square(square) + 'a');
}
char rank_notation(int square){
    return (char)(rank_from_square(square) + '1');
}
std::string square_notation(int square){
    return std::string{file_notation(square), rank_notation(square)};
}
char piece_symbol(PieceType piece_type, Player player){
    static std::map<PieceType, char> piece_map {
        {PieceType::king, 'k'},
        {PieceType::queen, 'q'},
        {PieceType::bishop, 'b'},
        {PieceType::knight, 'n'},
        {PieceType::rook, 'r'},
        {PieceType::pawn, 'p'}
    };
    char piece = piece_map[piece_type];
    if (player == Player::white){
        piece = toupper(piece);
    }
    return piece;
}

void bitboard_draw(std::uint64_t bitboard, int special_square){
    for (int rank = 7; rank >= 0; rank--){
        for (int file = 0; file < 8; file++){
            int square = rank * 8 + file;
            if (square == special_square){
                std::cout << "s"; 
            } else if ((bitboard >> square) & 1){
                std::cout << "1";
            } else {
                std::cout << ".";
            }
            std::cout << "\t";
        }
        std::cout << std::endl;
    }
}
template <typename type>
std::string move_lan(type move, bool uppercase_promotion){ // add exception in case of std::monostate
    // not sure why i wrote exception, assertion makes more sense
    if constexpr (std::is_same_v<type, MoveAny>) {
        std::string ret_str;
        std::visit([&ret_str, uppercase_promotion](auto&& move){
            assert((!std::is_same_v<typeof(move), std::monostate>));
            ret_str = move_lan(move, uppercase_promotion);
        }, move);
        return ret_str;
    }
    std::stringstream ss;
    if constexpr (!std::is_same_v<type, std::monostate> && !std::is_same_v<type, MoveAny>){
        int start = bitboard_to_square(move.start);
        int end = bitboard_to_square(move.end);
        ss << file_notation(start) << rank_notation(start);
        ss << file_notation(end) << rank_notation(end);
        if constexpr (std::is_same_v<type, PromotionMove> || std::is_same_v<type, PromotionCaptureMove>){
            Player player = uppercase_promotion ? Player::white : Player::black;
            ss << piece_symbol(move.promotion_type, player);
        }
    }
    
    return ss.str();
}
template std::string move_lan<MoveAny>(MoveAny move, bool uppercase_promotion);
template std::string move_lan<NormalMove>(NormalMove move, bool uppercase_promotion);
template std::string move_lan<CaptureMove>(CaptureMove move, bool uppercase_promotion);
template std::string move_lan<EnpassantMove>(EnpassantMove move, bool uppercase_promotion);
template std::string move_lan<CastleMove>(CastleMove move, bool uppercase_promotion);
template std::string move_lan<PromotionMove>(PromotionMove move, bool uppercase_promotion);
template std::string move_lan<PromotionCaptureMove>(PromotionCaptureMove move, bool uppercase_promotion);

template <typename type>
std::string move_san(type move, const Board &board_ref){ // add exception in case of std::monostate
    if constexpr (std::is_same_v<type, MoveAny>) {
        std::string ret_str;
        std::visit([&board_ref, &ret_str](auto&& move){
            assert((!std::is_same_v<typeof(move), std::monostate>));
            ret_str = move_san(move, board_ref);
        }, move);
        return ret_str;
    }
    Board board = board_ref;
    std::stringstream ss;
    if constexpr (!std::is_same_v<type, std::monostate> && !std::is_same_v<type, MoveAny>){
        if constexpr (std::is_same_v<type, NormalMove> || std::is_same_v<type, CaptureMove>){
            if (move.piece_type != PieceType::pawn){
                char piece = piece_symbol(move.piece_type, Player::white);
                ss << piece;
            }

            MoveList move_list;
            board.gen_move_list(move_list);
            if constexpr (std::is_same_v<type, NormalMove>) {
                if (move.piece_type != PieceType::pawn){
                    for (const NormalMove &tmp_move : move_list.normal_moves){
                        if (tmp_move.start == move.start){
                            continue;
                        }
                        if (tmp_move.end == move.end && tmp_move.piece_type == move.piece_type){
                            bool file_same = file_from_square(bitboard_to_square(tmp_move.start)) == 
                                            file_from_square(bitboard_to_square(move.start));
                            bool rank_same = rank_from_square(bitboard_to_square(tmp_move.start)) == 
                                            rank_from_square(bitboard_to_square(move.start));
                            if (!file_same){
                                ss << file_notation(bitboard_to_square(move.start));
                            } else if (!rank_same){
                                ss << rank_notation(bitboard_to_square(move.start));
                            } else {
                                ss << square_notation(bitboard_to_square(move.start));
                            }
                        }
                    }
                }                 
            }
            if constexpr (std::is_same_v<type, CaptureMove>) {
                if (move.piece_type != PieceType::pawn){
                    for (const CaptureMove &tmp_move : move_list.capture_moves){
                        if (tmp_move.start == move.start){
                            continue;
                        }
                        if (tmp_move.end == move.end && tmp_move.piece_type == move.piece_type){
                            bool file_same = file_from_square(bitboard_to_square(tmp_move.start)) == 
                                            file_from_square(bitboard_to_square(move.start));
                            bool rank_same = rank_from_square(bitboard_to_square(tmp_move.start)) == 
                                            rank_from_square(bitboard_to_square(move.start));
                            if (!file_same){
                                ss << file_notation(bitboard_to_square(move.start));
                            } else if (!rank_same){
                                ss << rank_notation(bitboard_to_square(move.start));
                            } else {
                                ss << square_notation(bitboard_to_square(move.start));
                            }
                        }
                    } 
                } else {
                    ss << file_notation(bitboard_to_square(move.start));
                }
                ss << "x";
            }
            int end = bitboard_to_square(move.end);
            ss << square_notation(end);
        } else if constexpr (std::is_same_v<type, CastleMove>) {
            if (file_from_square(bitboard_to_square(move.end)) == 2){
                ss << "O-O-O";
            } else {
                ss << "O-O";
            }
        } else {
            if constexpr (std::is_same_v<type, PromotionCaptureMove> || std::is_same_v<type, EnpassantMove>) {
                ss << file_notation(bitboard_to_square(move.start)) << "x";
            }
            ss << square_notation(bitboard_to_square(move.end));
            if constexpr (!std::is_same_v<type, EnpassantMove>) {
                ss << "=" << piece_symbol(move.promotion_type, Player::white);
            }
        }
        if (board.make_move(move)){
            if (board.is_in_check()){
                MoveList move_list;
                board.gen_move_list(move_list);
                if(board_is_checkmate(board)){
                    ss << "#";
                } else {
                    ss << "+";
                }
            }
        } else {
            assert(!"Trying to convert illegal move to SAN...");
        }
        board.unmake_move(move);
    }
    
    return ss.str();
}
template std::string move_san<MoveAny>(MoveAny move, const Board &board_ref);
template std::string move_san<NormalMove>(NormalMove move, const Board &board_ref);
template std::string move_san<CaptureMove>(CaptureMove move, const Board &board_ref);
template std::string move_san<EnpassantMove>(EnpassantMove move, const Board &board_ref);
template std::string move_san<CastleMove>(CastleMove move, const Board &board_ref);
template std::string move_san<PromotionMove>(PromotionMove move, const Board &board_ref);
template std::string move_san<PromotionCaptureMove>(PromotionCaptureMove move, const Board &board_ref);

void pv_print(const PVTable& table){
    for (int i = 0; i < table.get_size(); i++){
        PVEntry entry = table.get_table()[0][i];
        std::cout << move_lan(entry.move, true) << " ";
    }
    std::cout << std::endl;
}

int fencastle(char c){
    static std::map<char, int> map = {
        {'K', 0}, {'Q', 1}, {'k', 2}, {'q', 3}, {'-', -1}
    };
    if (map.find(c) == map.end()){
        throw FenException("invalid castle rights");
    }
    return map[c];
}
std::uint64_t fenenpassant(char letter, char number){
    if (!(letter >= 'a' && letter <= 'h') || !(number >= '1' && number <= '8')){
        throw FenException("invalid en passant square");
    }
    return square_to_bitboard(((letter - 'a') + (number - '1') * 8));
}
std::tuple<PieceType, Player> fenpiece(char c){
    static std::map<char, std::tuple<PieceType, Player>> map = {
        {'K', std::make_tuple(PieceType::king, Player::white)}, {'Q', std::make_tuple(PieceType::queen, Player::white)},
        {'B', std::make_tuple(PieceType::bishop, Player::white)}, {'N', std::make_tuple(PieceType::knight, Player::white)},
        {'R', std::make_tuple(PieceType::rook, Player::white)}, {'P', std::make_tuple(PieceType::pawn, Player::white)},
        {'k', std::make_tuple(PieceType::king, Player::black)}, {'q', std::make_tuple(PieceType::queen, Player::black)},
        {'b', std::make_tuple(PieceType::bishop, Player::black)}, {'n', std::make_tuple(PieceType::knight, Player::black)},
        {'r', std::make_tuple(PieceType::rook, Player::black)}, {'p', std::make_tuple(PieceType::pawn, Player::black)}
    };
    if (map.find(c) == map.end()){
        throw FenException("invalid piece");
    }
    return map[c];
}
Board board_from_fen(std::string fen, const ZobristNumbers zobrist_numbers){
    std::cout << "WARNING: trim fen string later..." << std::endl;

    std::array<std::uint64_t, 6> pieces{};
    std::array<std::uint64_t, 2> composites{};

    std::string::iterator it = fen.begin();
    int rank = 7;
    int file = 0;
    //rijesit fen.end(), treba bacit exception da fali ostatak stringa; nez sta ovaj komentar znaci!
    for (char c = *it; it != fen.end() && c != ' '; c = *(++it)){
        if (file == 8){
            if (c == '/'){
                file = 0;
                rank--;
            } else {
                throw FenException("too many pieces on rank");
            }
            continue;
        }
        if (c == '/'){
            throw FenException("too few pieces on rank");
        } else if (std::isdigit(c)){
            int number = c - '0';
            file += number;
        } else {
            auto [piece_type, player] = fenpiece(c);
            pieces[piece_type] |= square_to_bitboard((file + rank * 8));
            composites[player] |= square_to_bitboard((file + rank * 8));
            file++;
        }
    }

    Player player;
    char player_char = *(++it);
    if (player_char == 'w'){
        player = Player::white;
    } else if (player_char == 'b'){
        player = Player::black;
    } else {
        throw FenException("invalid player");
    }
    std::array<bool, 4> castle_rights {};
    it += 2;
    for (char c = *it; it != fen.end() && c != ' '; c = *(++it)){
        int i = fencastle(c);
        if (i == -1){
            it++;
            break;
        } else {
            castle_rights[i] = true;
        }
    }
    it += 1;

    std::uint64_t enpassant = 0;
    char letter = *(it++);
    if (letter != '-'){
        char number = *(it++);
        enpassant = fenenpassant(letter, number);
    }
    it += 1;
    std::string halfmove_str = "";
    for (char c = *it; it != fen.end() && c != ' '; c = *(++it)){
        halfmove_str += c;
    }
    int halfmoves = std::stoi(halfmove_str);
    it += 1;  //DANGEROUS IF HALFMOVE CLOCK NOT 1 DIGIT
    std::string ply_str = "";
    for (char c = *it; it != fen.end() && c != ' '; c = *(++it)){
        ply_str += c;
    }
    int ply = (std::stoi(ply_str) - 1) * 2;
    if (player == Player::black){
        ply++;
    }
    return Board(pieces, composites, castle_rights, enpassant, player, ply, halfmoves, zobrist_numbers);
}
std::string board_to_fen(const Board& board){
    std::stringstream ss;
    for (int rank = 7; rank >= 0; rank--){
        int empty_count = 0;
        for (int file = 0; file < 8; file++){
            int square = rank * 8 + file;
            bool piece_found = false;
            for (int i = 0; i < 6; i++){
                PieceType piece_type = (PieceType) i;
                if (is_bitboard_square_set(board.get_pieces()[piece_type], square)) {
                    if (empty_count != 0){
                        ss << empty_count;
                        empty_count = 0;
                    }
                    Player player = is_bitboard_square_set(board.get_composites()[Player::white], square)
                    ? Player::white : Player::black; 
                    ss << piece_symbol(piece_type, player);
                    piece_found = true;
                    break;
                }
            }
            if (!piece_found){
                empty_count++;
            }
        }
        if (empty_count != 0){
            ss << empty_count;
        }
        if (rank != 0){
            ss << "/";
        }
    }
    ss << " ";
    char player = board.get_current_player() == Player::white ? 'w' : 'b';
    ss << player;
    ss << " ";
    bool no_castle_rights = true;
    std::array<char, 4> castles {'K', 'Q', 'k', 'q'};
    for (int i = 0; i < 4; i++){
        if (board.get_castle_rights()[i]){
            ss << castles[i];
            no_castle_rights = false;
        }
    }
    if (no_castle_rights){
        ss << "-";
    }
    ss << " ";
    if (board.get_enpassant()){
        ss << square_notation(bitboard_to_square(board.get_enpassant()));
    } else {
        ss << "-";
    }
    ss << " ";
    ss << board.get_halfmove_clock();
    ss << " ";
    ss << board.get_fullmove_counter();

    return ss.str();
}
FenException::FenException(std::string message) : std::runtime_error("Invalid FEN: " + message){}
Board board_startpos(const ZobristNumbers zobrist_numbers){
    return board_from_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", zobrist_numbers);
}

MoveAny board_find_move_by_lan(std::string lan, const Board& board){
    std::transform(lan.begin(), lan.end(), lan.begin(), tolower);
    MoveList move_list;
    board.gen_move_list(move_list);
    for (const NormalMove& move : move_list.normal_moves){ 
        if (move_lan(move, false) == lan) return move; 
    }
    for (const CaptureMove& move : move_list.capture_moves){ 
        if (move_lan(move, false) == lan) return move; 
    }
    for (const CastleMove& move : move_list.castle_moves){ 
        if (move_lan(move, false) == lan) return move; 
    }
    for (const EnpassantMove& move : move_list.enpassant_moves){ 
        if (move_lan(move, false) == lan) return move; 
    }
    for (const PromotionMove& move : move_list.promotion_moves){ 
        if (move_lan(move, false) == lan) return move; 
    }
    for (const PromotionCaptureMove& move : move_list.promotion_capture_moves){
        if (move_lan(move, false) == lan) return move;
    }
    return MoveAny();
}
bool board_is_checkmate(Board board){
    auto check_legal = [&board](auto&& move){
        bool legal = false;
        if (board.make_move(move)){
            legal = true;
        }
        board.unmake_move(move);
        return legal;
    };
    MoveList move_list;
    board.gen_move_list(move_list);
    for (const NormalMove& move : move_list.normal_moves){ 
        if (check_legal(move)) { return false; }
    }
    for (const CaptureMove& move : move_list.capture_moves){ 
        if (check_legal(move)) { return false; }
    }
    for (const CastleMove& move : move_list.castle_moves){ 
        if (check_legal(move)) { return false; }
    }
    for (const EnpassantMove& move : move_list.enpassant_moves){ 
        if (check_legal(move)) { return false; }
    }
    for (const PromotionMove& move : move_list.promotion_moves){ 
        if (check_legal(move)) { return false; }
    }
    for (const PromotionCaptureMove& move : move_list.promotion_capture_moves){
        if (check_legal(move)) { return false; }
    }
    return true;
}
/*template <typename type>
bool board_is_move_pseudolegal(type move, const Board& board){
    if constexpr (std::is_same_v<type, MoveAny>) {
        bool pseudolegal = false;
        std::visit([&pseudolegal, &board](auto&& move){
            if constexpr (!std::is_same_v<typeof(move), std::monostate>) {
                pseudolegal = board_is_move_pseudolegal(move, board);
            } else {
                std::cerr << "bullshit move" << std::endl;
            }
        }, move);
        return pseudolegal;
    }
    MoveList move_list;
    board.gen_move_list(move_list);
        
    auto& list = move_list.get_list<type>();

    bool pseudolegal = std::find(list.begin(), list.end(), [move](type tmp_move){
        return move == tmp_move;
    }) == list.end();
    return pseudolegal;
}*/