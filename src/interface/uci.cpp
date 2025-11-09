#include "chess/bitboard.hpp"
#include "chess/board.hpp"
#include "chess/pieces.hpp"
#include "chess/search.hpp"
#include "utils.hpp"
#include <cmath>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <chrono>
#include <type_traits>
#include <variant>

void ids_time_test(int max_depth, int moves, std::ofstream &file){
    Board board = board_startpos(ZobristNumbers::random());
    TranspositionTable wtable;
    TranspositionTable btable;
    std::stringstream pgn;
    if (moves == 0){
        moves = 10000;
    }
    for (int i = 0; i < moves * 2; i++){
        PVTable old_pv(0);
        SearchResult res;
        std::chrono::high_resolution_clock::time_point begin = std::chrono::high_resolution_clock::now();
        std::array<int, 100> node_counts{};
        for (int depth = 1; depth <= max_depth; depth++){
            PVTable new_pv(depth);
            TranspositionTable& table = board.get_current_player() == Player::white ? wtable : btable;
            res = search(table, old_pv, new_pv, board, depth, node_counts[depth - 1]);
            //std::cout << "now: " << node_counts[depth - 1] << std::endl;
            old_pv = new_pv;
        }
        bool game_over = false; 
        std::visit([&](auto&& move){
            if constexpr (std::is_same_v<typeof(move), std::monostate>) {
                game_over = true;
            }
        }, res.move);
        if (game_over){
            break;
        }
        
        float abf = 0;
        for (int i = 0; i < max_depth - 1; i++){
            abf += (node_counts[i + 1] / static_cast<float>(node_counts[i])) / (max_depth - 1);
        }
        std::cout << "Actual average factor: " << abf << std::endl;
        file << "Actual average factor: " << abf << std::endl;
        
        std::cout << "Average branching factor: " << pow(node_counts[max_depth - 1], 1.0f/max_depth) << std::endl;
        file << "Average branching factor: " << pow(node_counts[max_depth - 1], 1.0f/max_depth) << std::endl;
        if (board.get_current_player() == Player::black){
            res.eval = -res.eval;
        }
        std::chrono::high_resolution_clock::time_point end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<float> duration = end - begin;
        std::stringstream ss;
        ss << (i + 2) / 2 << ". Move: " << move_lan(res.move, true) << " " << move_san(res.move, board) << 
        " Eval: " << res.eval << " Time: " <<
        duration.count() << "s" << std::endl;
        std::cout << ss.str();
        std::cout << board_to_fen(board) << std::endl;
        file << board_to_fen(board) << std::endl;
        file << ss.str();
        if (i % 2 == 0){
            pgn << (i + 2) / 2 << ". ";
        }
        pgn << move_san(res.move, board) << " ";
        std::visit([&](auto&& move){
            if constexpr (!std::is_same_v<typeof(move), std::monostate>) {
                board.make_move(move);
            }
        }, res.move);
    }
    file << pgn.str() << std::endl;
    std::cout << "Testing done!" << std::endl;

    //std::cout << "bestmove " << moveany_str(res.move) << " " << res.eval << std::endl;
}
void listen(){
    TranspositionTable transposition_table;
    std::optional<Board> board; 
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line == "uci") {
            std::cout << "id name JozaEngine PRO\n";
            std::cout << "id author Joza\n";
            std::cout << "uciok\n";
        }
        else if (line == "isready") {
            std::cout << "readyok\n";
        }
        else if (line.rfind("position", 0) == 0) {
            std::istringstream iss(line);
            std::string token;
            iss >> token;
            
            iss >> token;
            if (token == "startpos") {
                board = board_startpos(ZobristNumbers::random());
            }
            else if (token == "fen") {
                std::stringstream fen;
                for (int i = 0; i < 6; i++) {
                    std::string fen_token;
                    iss >> fen_token;
                    fen << fen_token;
                    if (i < 5){
                        fen << " ";
                    }
                }
                board = board_from_fen(fen.str(), ZobristNumbers::random());
            }
            while (iss >> token) {
                if (token == "moves") {
                    continue;
                }
                MoveAny move = board_find_move_by_lan(token, *board);
                std::visit([&board](auto&& move){
                    if constexpr (std::is_same_v<typeof(move), std::monostate>){
                        std::cerr << "bullshit move not possible on board" << std::endl;
                    } else {
                        board->make_move(move); // I shouldn't trust that this is legal nor that it isn't monostate.
                    }
                }, move);
            }
        }
        else if (line == "ucinewgame") {
            transposition_table = TranspositionTable();
        }
        else if (line.rfind("go", 0) == 0) {
            int max_depth = 6;
            PVTable old_pv(0);
            SearchResult res;
            for (int depth = 1; depth <= max_depth; depth++){
                PVTable new_pv(depth);
                int node_count = 0;
                res = search(transposition_table, old_pv, new_pv, *board, depth, node_count);
                if (board->get_current_player() == Player::black){
                    res.eval = -res.eval;
                }
                old_pv = new_pv;
            }
            std::cout << "bestmove " << move_lan(res.move, true) << " " << res.eval << std::endl;
            pv_print(old_pv);

            /*int index = board->get_hash() >> (64 - ZOBRIST_BITS);
            std::cout << moveany_str(transposition_table.table[index].best_move) << std::endl;
            std::cout << transposition_table.table[index].type << std::endl;
            std::visit([&](auto&& move) {
                board->make_move(move);
            }, res.move);
            board->print();
            index = board->get_hash() >> (64 - ZOBRIST_BITS);
            std::cout << moveany_str(transposition_table.table[index].best_move) << std::endl;
            std::cout << transposition_table.table[index].type << std::endl;*/
            //old_pv.print();
        }
        else if (line == "stop") {
            // Stop search early
        } else if (line == "test"){
            /*Board board = board_from_fen("2r5/2r2R2/8/8/8/7k/2Q5/7K w - - 0 1", ZobristNumbers::random());
            AttackMasks masks{};
            board.gen_attack_masks(masks);
            std::cout << "SEE: " << see(board, 53, 50, masks[50]) << std::endl;*/
            //bitboard_draw(masks[42], 42);
            std::ofstream file("logs/log2.txt");
            if (!file){
                std::cout << "File bad!" << std::endl;
            }
            ids_time_test(6, 0, file);
            file.close();
        } else if (line == "testsee"){
            Board board = board_from_fen("rn5r/pkpp2pp/8/1p1Pp3/4Q3/3P4/P3NbPP/RN1qBK1R w - - 0 22", ZobristNumbers::random());
            AttackMasks masks;
            board.gen_attack_masks(masks);
            std::cout << see(board, square_to_bitboard(5), square_to_bitboard(13), masks) << std::endl;
        }
        else if (line == "quit") {
            break;
        }
    }
}