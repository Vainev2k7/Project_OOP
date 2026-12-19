#ifndef PARKING_TESTS_TEST_HARNESS_H
#define PARKING_TESTS_TEST_HARNESS_H

#include <exception>
#include <iostream>
#include <string>

namespace parking::test {

inline int& passedCount() {
    static int count = 0;
    return count;
}

inline int& failedCount() {
    static int count = 0;
    return count;
}

inline void reportFailure(const char* file, int line, const std::string& msg) {
    ++failedCount();
    std::cerr << "[FAIL] " << file << ":" << line << " - " << msg << "\n";
}

inline int summarize(const std::string& suiteName) {
    std::cout << "[" << suiteName << "] Passed: " << passedCount()
              << ", Failed: " << failedCount() << "\n";
    return failedCount() == 0 ? 0 : 1;
}

} // namespace parking::test

#define CHECK(expr)                                                                 \
    do {                                                                            \
        if (expr) {                                                                 \
            ++parking::test::passedCount();                                         \
        } else {                                                                    \
            parking::test::reportFailure(__FILE__, __LINE__,                        \
                                         std::string("CHECK failed: ") + #expr);    \
        }                                                                           \
    } while (false)

#define CHECK_EQ(lhs, rhs)                                                          \
    do {                                                                            \
        if ((lhs) == (rhs)) {                                                       \
            ++parking::test::passedCount();                                         \
        } else {                                                                    \
            parking::test::reportFailure(__FILE__, __LINE__,                        \
                                         std::string("CHECK_EQ failed: ") + #lhs +  \
                                             " == " + #rhs);                        \
        }                                                                           \
    } while (false)

#define CHECK_THROWS(expr, ExcType)                                                 \
    do {                                                                            \
        bool caughtExpected = false;                                                \
        try {                                                                       \
            (void)(expr);                                                           \
        } catch (const ExcType&) {                                                  \
            caughtExpected = true;                                                  \
        } catch (const std::exception& e) {                                         \
            parking::test::reportFailure(                                           \
                __FILE__, __LINE__,                                                 \
                std::string("CHECK_THROWS wrong exception for ") + #expr + ": " +   \
                    e.what());                                                      \
            break;                                                                  \
        }                                                                           \
        if (caughtExpected) {                                                       \
            ++parking::test::passedCount();                                         \
        } else {                                                                    \
            parking::test::reportFailure(                                           \
                __FILE__, __LINE__,                                                 \
                std::string("CHECK_THROWS did not throw ") + #ExcType + ": " +      \
                    #expr);                                                         \
        }                                                                           \
    } while (false)

#define CHECK_NOTHROW(expr)                                                         \
    do {                                                                            \
        try {                                                                       \
            (void)(expr);                                                           \
            ++parking::test::passedCount();                                         \
        } catch (const std::exception& e) {                                         \
            parking::test::reportFailure(                                           \
                __FILE__, __LINE__,                                                 \
                std::string("CHECK_NOTHROW threw for ") + #expr + ": " + e.what()); \
        }                                                                           \
    } while (false)

#endif // PARKING_TESTS_TEST_HARNESS_H
