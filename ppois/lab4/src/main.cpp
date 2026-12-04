#include <iostream>
#include <stdexcept>

#include "ui/ConsoleMenu.h"

/** @brief Точка входа: консольное меню лабораторной №4. */
int main() {
    try {
        ConsoleMenu menu(std::cin, std::cout);
        menu.run();
    } catch (const std::runtime_error&) {
        std::cout << "\nВвод закрыт, выход.\n";   // Ctrl+D или конец файла с командами
    }
    return 0;
}
