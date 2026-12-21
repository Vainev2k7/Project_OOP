#include "domain/value/LicensePlate.h"
#include "domain/common/DomainError.h"
#include "domain/common/Types.h"
#include "TestHarness.h"

#include <map>
#include <string>

using parking::DomainError;
using parking::LicensePlate;
using parking::trimCopy;

int test_quy_plate() {
    // ===== trimCopy =====
    CHECK_EQ(trimCopy("  abc  "), std::string("abc"));
    CHECK_EQ(trimCopy("\t abc\r\n"), std::string("abc"));
    CHECK_EQ(trimCopy("a b"), std::string("a b"));      // khoảng trắng ở giữa giữ nguyên
    CHECK_EQ(trimCopy("    "), std::string(""));
    CHECK_EQ(trimCopy(""), std::string(""));

    // ===== Hợp lệ: chuẩn hoá =====
    CHECK_EQ(LicensePlate(" 59x1-123.45 ").value(), std::string("59X1-123.45"));
    CHECK(LicensePlate("59x1-123.45") == LicensePlate("59X1-123.45"));
    CHECK(!(LicensePlate("59x1-123.45") != LicensePlate("59X1-123.45")));
    CHECK(LicensePlate("59X1-12345") != LicensePlate("59X1-123.45"));   // giữ dấu chấm: hai biển khác nhau

    // ===== Biên độ dài =====
    CHECK_THROWS(LicensePlate("ABCD"), DomainError);              // 4
    CHECK_NOTHROW(LicensePlate("ABCDE"));                         // 5
    CHECK_NOTHROW(LicensePlate("ABCDEFGHIJ12345"));               // 15
    CHECK_THROWS(LicensePlate("ABCDEFGHIJ123456"), DomainError);  // 16
    CHECK_THROWS(LicensePlate("   ABCD   "), DomainError);        // dài 10 nhưng chỉ 4 sau khi trim

    // ===== Cố tình vi phạm =====
    CHECK_THROWS(LicensePlate(""), DomainError);
    CHECK_THROWS(LicensePlate("      "), DomainError);
    CHECK_THROWS(LicensePlate("59X1 123.45"), DomainError);   // dấu cách ở giữa: từ chối (Mục 0.2)
    CHECK_THROWS(LicensePlate("59X1@123.45"), DomainError);
    CHECK_THROWS(LicensePlate("59X1/123.45"), DomainError);
    CHECK_THROWS(LicensePlate("59X1_123.45"), DomainError);
    CHECK_THROWS(LicensePlate("59Đ1-123.45"), DomainError);   // chữ có dấu (UTF-8, byte âm)

    // ===== Làm khoá std::map (phục vụ SessionRegistry của Huy) =====
    std::map<LicensePlate, int> openByPlate;
    openByPlate[LicensePlate("59x1-123.45")] = 1;
    openByPlate[LicensePlate(" 59X1-123.45 ")] = 2;   // cùng biển sau chuẩn hoá: ghi đè, không thêm mới
    CHECK_EQ(openByPlate.size(), std::size_t{1});
    CHECK_EQ(openByPlate.at(LicensePlate("59X1-123.45")), 2);

    return testFailures() == 0 ? 0 : 1;
}