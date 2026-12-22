// Chạy tất cả test. Thêm test mới: khai báo `int test_xxx();` rồi gọi bên dưới.
#include "TestHarness.h"

int test_smoke();
int test_huy_pricing_session();
int test_pho_yc4();
int test_pho_mc2();
int test_pho_lot();
int test_flow();
int test_mc2();
int test_yc3();
int test_phong_integration();
int test_phong_lifetime_mc2();
int test_quy_clock();
int test_quy_datetime();
int test_quy_exit_quote();
int test_quy_fee();
int test_quy_hold();
int test_quy_hold_registry();
int test_quy_money();
int test_quy_plate();

int main() {
    test_smoke();
    test_huy_pricing_session();
    test_pho_yc4();
    test_pho_mc2();
    test_pho_lot();
    test_flow();
    test_mc2();
    test_yc3();
    test_phong_integration();
    test_phong_lifetime_mc2();
    test_quy_clock();
    test_quy_datetime();
    test_quy_exit_quote();
    test_quy_fee();
    test_quy_hold();
    test_quy_hold_registry();
    test_quy_money();
    test_quy_plate();
    return TEST_SUMMARY();
}
