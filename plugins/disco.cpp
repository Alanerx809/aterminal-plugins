#include "terminal_sdk.hpp"
#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <chrono>

static bool disco_enabled = true;
static size_t color_index = 0;

// Paleta neonowych kolorów ANSI + kolorowe symbole promptu
static const std::vector<std::string> DISCO_PROMPTS = {
    "\033[1;35m[~ DISCO ~]\033[0m \033[1;36m>>\033[0m ", // Magenta + Cyan
    "\033[1;36m[* DISCO *]\033[0m \033[1;33m>>\033[0m ", // Cyan + Żółty
    "\033[1;32m[# DISCO #]\033[0m \033[1;35m>>\033[0m ", // Zielony + Magenta
    "\033[1;33m[@ DISCO @]\033[0m \033[1;31m>>\033[0m ", // Żółty + Czerwony
    "\033[1;34m[+ DISCO +]\033[0m \033[1;32m>>\033[0m ", // Niebieski + Zielony
    "\033[1;31m[! DISCO !]\033[0m \033[1;34m>>\033[0m "  // Czerwony + Niebieski
};

static const std::string DEFAULT_PROMPT = "\033[1;32mmoj-shell\033[0m > ";

static void apply_next_disco_prompt(TerminalContext* ctx) {
    if (!disco_enabled) {
        ctx->set_prompt(DEFAULT_PROMPT);
        return;
    }
    ctx->set_prompt(DISCO_PROMPTS[color_index]);
    color_index = (color_index + 1) % DISCO_PROMPTS.size();
}

static void play_party_animation(TerminalContext* ctx) {
    const std::vector<std::string> colors = {
        "\033[1;31m", "\033[1;33m", "\033[1;32m",
        "\033[1;36m", "\033[1;34m", "\033[1;35m"
    };

    std::cout << "\033[?25l"; // Ukryj kursor na czas animacji
    for (int i = 0; i < 18; ++i) {
        const std::string& c = colors[i % colors.size()];
        std::cout << "\r" << c
                  << "  * . +   D I S C O   M O D E   A C T I V E   + . *  "
                  << "\033[0m" << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(85));
    }
    std::cout << "\r\033[K\033[?25h"; // Wyczyść linię i przywróć kursor
    apply_next_disco_prompt(ctx);
}

extern "C" void on_configure(TerminalContext* ctx) {
    auto choice = ctx->show_checkbox_modal("KONFIGURACJA MOTYWU DISCO", {
        "Wlacz motyw Disco przy starcie terminala",
        "Uruchom animacje imprezowa po zapisaniu"
    });

    bool enable = false;
    bool party = false;
    for (const auto& item : choice) {
        if (item.find("Wlacz") != std::string::npos) enable = true;
        if (item.find("animacje") != std::string::npos) party = true;
    }

    disco_enabled = enable;
    ctx->save_config("disco-plugin", "enabled", disco_enabled ? "1" : "0");
    apply_next_disco_prompt(ctx);

    if (party && disco_enabled) {
        play_party_animation(ctx);
    }
}

extern "C" void on_plugin_load(TerminalContext* ctx) {
    disco_enabled = (ctx->load_config("disco-plugin", "enabled", "1") == "1");
    apply_next_disco_prompt(ctx);

    // Poprawiona sygnatura: const std::string& -> std::string
    ctx->on_before_command([ctx](const std::string& input) -> std::string {
        if (disco_enabled) {
            apply_next_disco_prompt(ctx);
        }
        return input;
    });

    // Skrót Ctrl+D przełącza tryb Disco w locie
    ctx->register_shortcut("Ctrl+D", [ctx]() {
        disco_enabled = !disco_enabled;
        ctx->save_config("disco-plugin", "enabled", disco_enabled ? "1" : "0");
        apply_next_disco_prompt(ctx);
        std::cout << "\n[Disco] Tryb " << (disco_enabled ? "WLACZONY" : "WYLACZONY") << "\n";
    });

    // Komenda `disco`
    ctx->register_command("disco", {"--on", "--off", "--party"}, [ctx](const std::vector<std::string>& args) {
        if (!args.empty()) {
            if (args[0] == "--on") {
                disco_enabled = true;
            } else if (args[0] == "--off") {
                disco_enabled = false;
            } else if (args[0] == "--party") {
                disco_enabled = true;
                ctx->save_config("disco-plugin", "enabled", "1");
                play_party_animation(ctx);
                return;
            }
        } else {
            disco_enabled = !disco_enabled;
        }

        ctx->save_config("disco-plugin", "enabled", disco_enabled ? "1" : "0");
        apply_next_disco_prompt(ctx);
        std::cout << "[Disco] Motyw " << (disco_enabled ? "\033[1;35mWLACZONY\033[0m" : "WYLACZONY") << ".\n";
    }, true);
}