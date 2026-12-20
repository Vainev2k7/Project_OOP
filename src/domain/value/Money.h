#ifndef PARKING_DOMAIN_MONEY_H
#define PARKING_DOMAIN_MONEY_H

#include <cstdint>
namespace parking
{
    class Money
    {
        // CAM KET:
        //  vnd_ >= 0 trong suot ovng doi; thiet lap o constructor (nem DomainError neu am)
        // Bat bien: khong setter, moi phep tinh se tra ve mot Money moi, khong thay doi cac Money cu
        // Cong/ nhan neu tran int64 se bi tu choi bang DomainError, khong bao gio tran ngam

    public:
        explicit Money(std::int64_t vnd = 0); // constructor Money truyen 1 tham so va luon explicit
        std::int64_t vnd() const noexcept { return vnd_; };
        Money operator+(const Money &other) const;
        Money checkedSub(const Money &other) const;
        Money subFloorZero(const Money &other) const noexcept; //Cam ket Money se khong bao gio < 0, su dung noexcept vi ham khong co truong hop dau vao nao that bai, khong can nem ngoai le
        Money times(int factor) const;
        bool operator==(const Money &other) const noexcept { return vnd_ == other.vnd_; };
        bool operator!=(const Money &other) const noexcept { return !(*this == other); };
        bool operator<(const Money &other) const noexcept { return vnd_ < other.vnd_; };
        bool operator<=(const Money &other) const noexcept { return vnd_ <= other.vnd_; };
        bool operator>(const Money &other) const noexcept { return vnd_ > other.vnd_; };
        bool operator>=(const Money &other) const noexcept { return vnd_ >= other.vnd_; };
    private:
        std::int64_t vnd_;
    };
}

#endif