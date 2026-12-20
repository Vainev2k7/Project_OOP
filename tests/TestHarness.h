#ifndef PARKING_TESTS_TESTHARNESS_H
#define PARKING_TESTS_TESTHARNESS_H

// Harness test tự viết dùng chung cho toàn nhóm (không dùng framework). Mã thoát khác 0 nếu có ca trượt.
// Dùng: TEST_CASE(ten) { CHECK(...); } rồi gọi RUN_TEST(ten) trong hàm test_xxx().
#include <exception>
#include <iostream>
#include <string>

namespace testharness {
inline int& failures() { static int n = 0; return n; }
inline int& checks() { static int n = 0; return n; }

inline void reportFailure(const char* file, int line, const std::string& msg) {
    ++failures();
    std::cerr << "  [FAIL] " << file << ':' << line << " - " << msg << '\n';
}
}  // namespace testharness

// Tương thích test của Quý (tests/test_quy_*.cpp gọi testFailures() ngoài namespace).
inline int& testFailures() { return testharness::failures(); }

#define CHECK(cond)                                                                         \
    do {                                                                                    \
        ++testharness::checks();                                                            \
        if (!(cond)) {                                                                      \
            testharness::reportFailure(__FILE__, __LINE__,                                  \
                                       std::string("CHECK failed: ") + #cond);              \
        }                                                                                   \
    } while (0)

#define CHECK_EQ(lhs, rhs)                                                                  \
    do {                                                                                    \
        ++testharness::checks();                                                            \
        if (!((lhs) == (rhs))) {                                                            \
            testharness::reportFailure(__FILE__, __LINE__,                                  \
                                       std::string("CHECK_EQ failed: ") + #lhs + " == " +   \
                                           #rhs);                                           \
        }                                                                                   \
    } while (0)

// Kỳ vọng biểu thức ném đúng kiểu ngoại lệ (dùng cho ca cố tình vi phạm cam kết).
#define CHECK_THROWS(expr, ExType)                                                          \
    do {                                                                                    \
        ++testharness::checks();                                                            \
        bool caughtExpected_ = false;                                                       \
        bool caughtWrong_ = false;                                                          \
        try {                                                                               \
            (void)(expr);                                                                   \
        } catch (const ExType&) {                                                           \
            caughtExpected_ = true;                                                         \
        } catch (const std::exception& e_) {                                                \
            caughtWrong_ = true;                                                            \
            testharness::reportFailure(                                                     \
                __FILE__, __LINE__,                                                         \
                std::string("CHECK_THROWS wrong exception for ") + #expr + ": " +           \
                    e_.what());                                                             \
        } catch (...) {                                                                     \
            caughtWrong_ = true;                                                            \
            testharness::reportFailure(                                                     \
                __FILE__, __LINE__,                                                         \
                std::string("CHECK_THROWS unknown exception for ") + #expr);                \
        }                                                                                   \
        if (!caughtExpected_ && !caughtWrong_) {                                            \
            testharness::reportFailure(                                                     \
                __FILE__, __LINE__,                                                         \
                std::string("CHECK_THROWS did not throw ") + #ExType + ": " + #expr);       \
        }                                                                                   \
    } while (0)

#define CHECK_NOTHROW(expr)                                                                 \
    do {                                                                                    \
        ++testharness::checks();                                                            \
        try {                                                                               \
            (void)(expr);                                                                   \
        } catch (const std::exception& e_) {                                                \
            testharness::reportFailure(                                                     \
                __FILE__, __LINE__,                                                         \
                std::string("CHECK_NOTHROW threw for ") + #expr + ": " + e_.what());        \
        } catch (...) {                                                                     \
            testharness::reportFailure(                                                     \
                __FILE__, __LINE__,                                                         \
                std::string("CHECK_NOTHROW threw unknown exception for ") + #expr);         \
        }                                                                                   \
    } while (0)

#define TEST_CASE(name) static void name()
#define RUN_TEST(name)                                                                      \
    do {                                                                                    \
        std::cout << "[RUN ] " #name "\n";                                                  \
        name();                                                                             \
    } while (0)

#define TEST_SUMMARY()                                                                      \
    (std::cout << (testharness::failures() ? "FAILED: " : "OK: ")                           \
               << testharness::checks() << " checks, " << testharness::failures()           \
               << " failures\n",                                                            \
     testharness::failures() ? 1 : 0)

#endif  // PARKING_TESTS_TESTHARNESS_H
