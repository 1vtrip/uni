#pragma once
#include <istream>
#include <ostream>
#include <string>

/**
 * @brief Безопасный ввод для меню.
 * @details Всё читается целой строкой через getline и уже потом разбирается:
 *          мусор вместо числа не ломает поток. При ошибке выводится подсказка и вопрос повторяется.
 *          Если ввод закрыт (Ctrl+D), бросается std::runtime_error, чтобы меню завершилось.
 */
class Input {
public:
    /** @brief Ввод из in, подсказки и сообщения об ошибках — в out. */
    Input(std::istream& in, std::ostream& out);

    /** @brief Непустая строка без пробелов по краям. */
    std::string readLine(const std::string& prompt);
    /** @brief Целое число от min до max включительно; «12abc» не принимается. */
    int readInt(const std::string& prompt, int min, int max);

private:
    /** @brief Одна строка ввода. @throws std::runtime_error если ввод закрыт */
    std::string nextLine(const std::string& prompt);

    std::istream& in_;
    std::ostream& out_;
};
