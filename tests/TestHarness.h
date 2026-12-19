#ifndef PARKING_TESTS_TESTHARNESS_H
#define PARKING_TESTS_TESTHARNESS_H
// shortcut: bản tạm cho đến khi có TestHarness của Phong; thay bằng bản thật khi ghép.
#include <iostream>

inline int& testFailures() { static int n = 0; return n; }

#define CHECK(cond) \
    do { if (!(cond)) { ++testFailures(); std::cerr << __FILE__ << ":" << __LINE__ << " CHECK(" #cond ") trượt\n"; } } while (0)
#define CHECK_EQ(a, b) CHECK((a) == (b))
#define CHECK_THROWS(expr, Ex) \
    do { bool caught_ = false; try { (void)(expr); } catch (const Ex&) { caught_ = true; } catch (...) {} \
         if (!caught_) { ++testFailures(); std::cerr << __FILE__ << ":" << __LINE__ << " không ném " #Ex "\n"; } } while (0)
#define CHECK_NOTHROW(expr) \
    do { try { (void)(expr); } catch (...) { ++testFailures(); std::cerr << __FILE__ << ":" << __LINE__ << " ném lỗi ngoài ý muốn\n"; } } while (0)

#endif