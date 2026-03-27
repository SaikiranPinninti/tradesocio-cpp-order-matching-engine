#include "concurrent_engine.hpp"

#include <iostream>
#include <string>

int main() {
    ConcurrentMatchingEngine engine;

    std::cout << "Concurrent Order Matching Engine\n";
    std::cout << "Commands:\n";
    std::cout << "  NEW <id> <BUY|SELL> <price> <qty>\n";
    std::cout << "  CANCEL <id>\n";
    std::cout << "  MODIFY <id> <new_price> <new_qty>\n";
    std::cout << "  PRINT\n";
    std::cout << "  EXIT\n\n";

    std::string line;
    while (std::getline(std::cin, line)) {
        if (line == "EXIT") {
            break;
        }

        try {
            std::cout << engine.submit(line) << std::endl;
        } catch (const std::exception& ex) {
            std::cout << "ERROR: " << ex.what() << std::endl;
        }
    }

    engine.stop();
    return 0;
}