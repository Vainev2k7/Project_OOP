// Chạy tất cả test. Thêm test mới: khai báo `int test_xxx();` rồi gọi bên dưới.
#include "TestHarness.h"

int test_smoke();

int main() {
    test_smoke();
    return TEST_SUMMARY();
}
