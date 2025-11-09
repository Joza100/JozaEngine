#include "printer.hpp"
#include "chess/search.hpp"
#include "utils.hpp"
#include <iostream>

Printer::Printer(bool print_to_console, std::ofstream& file) : print_to_console(print_to_console), file(file){}

template <typename type>
void print_bestmove(SearchResult res){
    std::cout << "bestmove " << move_lan(res.move) << " " << res.eval << std::endl;
}
