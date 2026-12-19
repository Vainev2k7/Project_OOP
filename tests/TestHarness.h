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
