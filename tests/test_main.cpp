// Chạy tất cả test. Thêm test mới: khai báo `int test_xxx();` rồi gọi bên dưới.
#include "TestHarness.h"

int test_smoke();
int test_yc3();
int test_mc2();

int main() {
    test_smoke();
    test_yc3();
    test_mc2();
    return TEST_SUMMARY();
}
