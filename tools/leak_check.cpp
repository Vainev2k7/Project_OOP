// Kiểm rò rỉ heap trên Windows (không có LeakSanitizer): thay operator new/delete toàn cục bằng bản có đếm,
// chạy cả bộ test hai lượt (lượt 1 để thư viện cấp phát bộ đệm một lần), lượt 2 phải trả lại đúng số khối.
// Chỉ bắt rò rỉ qua new (đủ cho mã này: unique_ptr, container); KHÔNG bắt malloc/FILE*.
// Công cụ kiểm thử, không thuộc domain nên được phép dùng new/delete/malloc.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

namespace {
long long liveBlocks = 0;
}

void* operator new(std::size_t n) {
    void* p = std::malloc(n != 0 ? n : 1);
    if (p == nullptr) throw std::bad_alloc();
    ++liveBlocks;
    return p;
}
void* operator new[](std::size_t n) { return operator new(n); }
void operator delete(void* p) noexcept {
    if (p != nullptr) --liveBlocks;
    std::free(p);
}
void operator delete[](void* p) noexcept { operator delete(p); }
void operator delete(void* p, std::size_t) noexcept { operator delete(p); }
void operator delete[](void* p, std::size_t) noexcept { operator delete(p); }

int run_all_tests();  // main() của tests/test_main.cpp, đổi tên bằng -Dmain=run_all_tests

int main(int argc, char** argv) {
    // --selftest: cố tình rò rỉ một khối để chứng minh bộ đếm bắt được.
    const bool selftest = argc > 1 && std::strcmp(argv[1], "--selftest") == 0;

    const int first = run_all_tests();
    const long long before = liveBlocks;
    const int second = run_all_tests();
    if (selftest) {
        static int* volatile sink;
        sink = new int(1);
        (void)sink;
    }
    const long long leakedBlocks = liveBlocks - before;

    std::fprintf(stderr, "LEAK CHECK: %lld khoi chua giai phong sau mot luot test\n", leakedBlocks);
    return (first == 0 && second == 0 && leakedBlocks == 0) ? 0 : 1;
}
