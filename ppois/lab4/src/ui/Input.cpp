#include "ui/Input.h"

#include <sstream>
#include <stdexcept>

namespace {

/** @brief Символы, которые считаются пробелами по краям строки. */
const char* const SPACES = " \t\r";

/** @brief Строка без пробелов по краям. */
std::string trim(const std::string& text) {
    std::size_t begin = text.find_first_not_of(SPACES);
    if (begin == std::string::npos) {
        return "";
    }
    std::size_t end = text.find_last_not_of(SPACES);
    return text.substr(begin, end - begin + 1);
}

}  // namespace

Input::Input(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

std::string Input::nextLine(const std::string& prompt) {
    out_ << prompt;
    std::string line;
    if (!std::getline(in_, line)) {
        throw std::runtime_error("Ввод закрыт");
    }
    return trim(line);
}

std::string Input::readLine(const std::string& prompt) {
    while (true) {
        std::string line = nextLine(prompt);
        if (!line.empty()) {
            return line;
        }
        out_ << "  Строка не может быть пустой.\n";
    }
}

int Input::readInt(const std::string& prompt, int min, int max) {
    while (true) {
        std::istringstream parser(nextLine(prompt));
        int value = 0;
        char extra = 0;
        if (!(parser >> value) || parser >> extra) {
            out_ << "  Введите целое число.\n";
        } else if (value < min || value > max) {
            out_ << "  Число должно быть от " << min << " до " << max << ".\n";
        } else {
            return value;
        }
    }
}
