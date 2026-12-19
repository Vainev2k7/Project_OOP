<<<<<<< HEAD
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
=======
#ifndef PARKING_TESTS_TESTHARNESS_H
#define PARKING_TESTS_TESTHARNESS_H

// Harness test tự viết (không dùng framework). Mã thoát khác 0 nếu có ca trượt.
// Dùng: TEST_CASE(ten) { CHECK(...); }  rồi gọi RUN_TEST(ten) trong main.
#include <exception>
#include <iostream>
#include <sstream>

namespace testharness {
inline int& failures() { static int n = 0; return n; }
inline int& checks() { static int n = 0; return n; }
}  // namespace testharness

#define CHECK(cond)                                                                      \
    do {                                                                                 \
        ++testharness::checks();                                                         \
        if (!(cond)) {                                                                   \
            ++testharness::failures();                                                   \
            std::cerr << "  FAIL " << __FILE__ << ':' << __LINE__ << "  " #cond << '\n'; \
        }                                                                                \
    } while (0)

#define CHECK_EQ(a, b) CHECK((a) == (b))

// Kỳ vọng biểu thức ném đúng kiểu ngoại lệ (dùng cho ca cố tình vi phạm cam kết).
#define CHECK_THROWS(expr, ExType)                       \
    do {                                                 \
        bool thrown_ = false;                            \
        try { (void)(expr); } catch (const ExType&) { thrown_ = true; } catch (...) {} \
        CHECK(thrown_);                                  \
    } while (0)

#define CHECK_NOTHROW(expr)                              \
    do {                                                 \
        bool ok_ = true;                                 \
        try { (void)(expr); } catch (...) { ok_ = false; } \
        CHECK(ok_);                                      \
    } while (0)

#define TEST_CASE(name) static void name()
#define RUN_TEST(name)                                   \
    do {                                                 \
        std::cout << "[RUN ] " #name "\n";               \
        name();                                          \
    } while (0)

#define TEST_SUMMARY()                                                                 \
    (std::cout << (testharness::failures() ? "FAILED: " : "OK: ")                      \
               << testharness::checks() << " checks, " << testharness::failures()      \
               << " failures\n",                                                       \
     testharness::failures() ? 1 : 0)

#endif
>>>>>>> group/main
