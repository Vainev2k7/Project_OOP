// Chạy tất cả test. Thêm test mới: khai báo `int test_xxx();` rồi gọi bên dưới.
#include "TestHarness.h"

int test_smoke();
int test_pho_yc4();
int test_pho_mc2();

int main() {
    test_smoke();
    test_pho_yc4();
    test_pho_mc2();
    return TEST_SUMMARY();
}
