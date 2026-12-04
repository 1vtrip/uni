#include <gtest/gtest.h>

#include <sstream>
#include <stdexcept>

#include "sort/Student.h"

TEST(Student, ConstructorStoresFields) {
    Student student("Иванов", 521704, 8.5);
    EXPECT_EQ(student.name(), "Иванов");
    EXPECT_EQ(student.group(), 521704);
    EXPECT_DOUBLE_EQ(student.averageMark(), 8.5);
}

TEST(Student, BoundaryMarksAreAllowed) {
    EXPECT_NO_THROW(Student("Иванов", 1, Student::MIN_MARK));
    EXPECT_NO_THROW(Student("Иванов", 1, Student::MAX_MARK));
}

TEST(Student, EmptyNameThrows) {
    EXPECT_THROW(Student("", 521704, 8.5), std::invalid_argument);
}

TEST(Student, MarkOutOfRangeThrows) {
    EXPECT_THROW(Student("Иванов", 521704, -0.5), std::invalid_argument);
    EXPECT_THROW(Student("Иванов", 521704, 10.5), std::invalid_argument);
}

TEST(Student, LessComparesByMark) {
    Student weak("Яковлев", 1, 6.0);
    Student strong("Андреев", 1, 9.0);
    EXPECT_TRUE(weak < strong);
    EXPECT_FALSE(strong < weak);
}

TEST(Student, LessWithEqualMarkComparesByName) {
    Student first("Андреев", 1, 7.0);
    Student second("Борисов", 1, 7.0);
    EXPECT_TRUE(first < second);
    EXPECT_FALSE(second < first);
}

TEST(Student, EqualityChecksAllFields) {
    Student original("Иванов", 521704, 8.5);
    EXPECT_TRUE(original == Student("Иванов", 521704, 8.5));
    EXPECT_TRUE(original != Student("Петров", 521704, 8.5));
    EXPECT_TRUE(original != Student("Иванов", 521705, 8.5));
    EXPECT_TRUE(original != Student("Иванов", 521704, 9.0));
}

TEST(Student, OutputOperator) {
    std::ostringstream out;
    out << Student("Иванов", 521704, 8.5);
    EXPECT_EQ(out.str(), "Иванов (521704), 8.5");
}
