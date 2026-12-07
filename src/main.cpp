#include <iostream>
#include <string>

#include "game.hpp"
#include "bot_strategy.hpp"
#include "random.hpp"

int main(int argc, char** argv) {
    std::string strategyName = (argc > 1) ? argv[1] : "adventurer";

    if (strategyName == "-h" || strategyName == "--help") {
        std::cout << "Использование: ./jackal [random|explorer|adventurer|smart] [seed]\n";
        return 0;
    }

    if (argc > 2) {
        try { rnd::seed(static_cast<unsigned>(std::stoul(argv[2]))); }
        catch (...) { std::cerr << "Некорректный seed, используется случайный\n"; }
    }

    auto strategy = makeStrategy(strategyName);
    if (!strategy) {
        std::cerr << "Неизвестная стратегия: " << strategyName
                  << ". Доступно: random, explorer, adventurer, smart\n";
        return 1;
    }

    Game game(12, 12, std::move(strategy));
    game.run();
    return 0;
}