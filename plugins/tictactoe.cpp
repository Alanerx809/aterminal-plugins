#include "terminal_sdk.hpp"
#include <iostream>
#include <vector>
#include <string>
#include <array>
#include <algorithm>

namespace {

using Board = std::array<char, 9>;

void print_board(const Board& b) {
    auto format_cell = [&](int idx) -> std::string {
        char c = b[idx];
        if (c == 'X') return "\033[1;36mX\033[0m";
        if (c == 'O') return "\033[1;33mO\033[0m";
        return "\033[90m" + std::to_string(idx + 1) + "\033[0m";
    };

    std::cout << "\n";
    for (int r = 0; r < 3; ++r) {
        std::cout << "  " << format_cell(r * 3)
                  << " | " << format_cell(r * 3 + 1)
                  << " | " << format_cell(r * 3 + 2) << "\n";
        if (r < 2) {
            std::cout << " ---+---+---\n";
        }
    }
    std::cout << "\n";
}

char check_winner(const Board& b) {
    const int lines[8][3] = {
        {0, 1, 2}, {3, 4, 5}, {6, 7, 8}, // wiersze
        {0, 3, 6}, {1, 4, 7}, {2, 5, 8}, // kolumny
        {0, 4, 8}, {2, 4, 6}             // przekątne
    };
    for (const auto& l : lines) {
        if (b[l[0]] != ' ' && b[l[0]] == b[l[1]] && b[l[1]] == b[l[2]]) {
            return b[l[0]];
        }
    }
    return ' ';
}

bool is_board_full(const Board& b) {
    return std::none_of(b.begin(), b.end(), [](char c) { return c == ' '; });
}

int minimax(Board& b, int depth, bool is_maximizing) {
    char winner = check_winner(b);
    if (winner == 'O') return 10 - depth;
    if (winner == 'X') return depth - 10;
    if (is_board_full(b)) return 0;

    if (is_maximizing) {
        int best = -1000;
        for (int i = 0; i < 9; ++i) {
            if (b[i] == ' ') {
                b[i] = 'O';
                best = std::max(best, minimax(b, depth + 1, false));
                b[i] = ' ';
            }
        }
        return best;
    } else {
        int best = 1000;
        for (int i = 0; i < 9; ++i) {
            if (b[i] == ' ') {
                b[i] = 'X';
                best = std::min(best, minimax(b, depth + 1, true));
                b[i] = ' ';
            }
        }
        return best;
    }
}

int get_best_ai_move(Board b) {
    int best_val = -1000;
    int best_move = -1;
    for (int i = 0; i < 9; ++i) {
        if (b[i] == ' ') {
            b[i] = 'O';
            int move_val = minimax(b, 0, false);
            b[i] = ' ';
            if (move_val > best_val) {
                best_move = i;
                best_val = move_val;
            }
        }
    }
    return best_move;
}

void start_game(TerminalContext* ctx, bool pvp_mode) {
    Board board;
    board.fill(' ');
    char current_player = 'X';

    std::cout << "\033[1;35m=== KOLKO I KRZYZYK (Tic-Tac-Toe) ===\033[0m\n";
    std::cout << "Tryb: " << (pvp_mode ? "2 Graczy (X vs O)" : "Gracz (X) vs AI (O)") << "\n";
    std::cout << "Wpisz numer pola (1-9) lub 'q', aby wyjsc z gry.\n";

    while (true) {
        print_board(board);

        char winner = check_winner(board);
        if (winner != ' ') {
            std::cout << "\033[1;32mWygral gracz " << winner << "!\033[0m\n\n";
            break;
        }
        if (is_board_full(board)) {
            std::cout << "\033[1;33mRemis! Brak wolnych pol.\033[0m\n\n";
            break;
        }

        if (!pvp_mode && current_player == 'O') {
            int ai_move = get_best_ai_move(board);
            if (ai_move != -1) {
                board[ai_move] = 'O';
                std::cout << "AI (O) wybiera pole: " << (ai_move + 1) << "\n";
            }
            current_player = 'X';
            continue;
        }

        std::string prompt = std::string("Ruch gracza [") + current_player + "] (1-9): ";
        std::string input = ctx->ask_input(prompt);

        if (input == "q" || input == "Q" || input == "exit") {
            std::cout << "Przerwano gre.\n\n";
            break;
        }

        if (input.size() != 1 || input[0] < '1' || input[0] > '9') {
            std::cout << "\033[1;31mNieprawidlowy ruch! Wybierz cyfre od 1 do 9.\033[0m\n";
            continue;
        }

        int idx = input[0] - '1';
        if (board[idx] != ' ') {
            std::cout << "\033[1;31mTo pole jest juz zajete! Wybierz inne.\033[0m\n";
            continue;
        }

        board[idx] = current_player;
        current_player = (current_player == 'X') ? 'O' : 'X';
    }
}

} // namespace

extern "C" void on_plugin_load(TerminalContext* ctx) {
    ctx->register_command("tictactoe", {"--ai", "--pvp"}, [ctx](const std::vector<std::string>& args) {
        bool pvp = (!args.empty() && args[0] == "--pvp");
        start_game(ctx, pvp);
    }, true);
}