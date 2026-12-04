#pragma once
#include <ostream>
#include <string>

/**
 * @brief Студент: свой класс, массив объектов которого сортируется в задании 1.
 * @details Порядок по умолчанию (operator<): по среднему баллу, при равенстве — по имени.
 */
class Student {
public:
    /** @brief Минимально допустимый средний балл. */
    static constexpr double MIN_MARK = 0.0;
    /** @brief Максимально допустимый средний балл. */
    static constexpr double MAX_MARK = 10.0;

    /**
     * @brief Создаёт студента.
     * @throws std::invalid_argument если имя пустое или балл вне [MIN_MARK; MAX_MARK]
     */
    Student(const std::string& name, int group, double averageMark);

    /** @brief Имя студента. */
    const std::string& name() const;
    /** @brief Номер группы. */
    int group() const;
    /** @brief Средний балл. */
    double averageMark() const;

    /** @brief Сравнение «меньше»: по среднему баллу, при равенстве — по имени. */
    bool operator<(const Student& other) const;
    /** @brief Равенство по всем полям. */
    bool operator==(const Student& other) const;
    /** @brief Неравенство через operator==. */
    bool operator!=(const Student& other) const;

    /** @brief Вывод в виде «Иванов (521704), 8.5». */
    friend std::ostream& operator<<(std::ostream& out, const Student& student);

private:
    std::string name_;
    int group_;
    double averageMark_;
};
