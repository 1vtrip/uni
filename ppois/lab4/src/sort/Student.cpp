#include "sort/Student.h"

#include <stdexcept>

Student::Student(const std::string& name, int group, double averageMark)
    : name_(name), group_(group), averageMark_(averageMark) {
    if (name_.empty()) {
        throw std::invalid_argument("Имя студента не может быть пустым");
    }
    if (averageMark_ < MIN_MARK || averageMark_ > MAX_MARK) {
        throw std::invalid_argument("Средний балл должен быть от 0 до 10");
    }
}

const std::string& Student::name() const {
    return name_;
}

int Student::group() const {
    return group_;
}

double Student::averageMark() const {
    return averageMark_;
}

bool Student::operator<(const Student& other) const {
    if (averageMark_ != other.averageMark_) {
        return averageMark_ < other.averageMark_;
    }
    return name_ < other.name_;
}

bool Student::operator==(const Student& other) const {
    return name_ == other.name_ && group_ == other.group_ && averageMark_ == other.averageMark_;
}

bool Student::operator!=(const Student& other) const {
    return !(*this == other);
}

std::ostream& operator<<(std::ostream& out, const Student& student) {
    out << student.name_ << " (" << student.group_ << "), " << student.averageMark_;
    return out;
}
