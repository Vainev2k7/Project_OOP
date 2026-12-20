// Chạy tất cả test. Thêm test mới: khai báo `int test_xxx();` rồi gọi bên dưới.
#include "TestHarness.h"

int test_smoke();
int test_pho_yc4();
int test_pho_mc2();
int test_mc2();
int test_yc3();
int test_phong_integration();
int test_phong_lifetime_mc2();

int main() {
    test_smoke();
    test_pho_yc4();
    test_pho_mc2();
    test_mc2();
    test_yc3();
    test_phong_integration();
    test_phong_lifetime_mc2();
    return TEST_SUMMARY();
}
