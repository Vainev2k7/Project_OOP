// Lớp ném ngoại lệ
#ifndef PARKING_DOMAIN_DOMAINERROR_H
#define PARKING_DOMAIN_DOMAINERROR_H
#include <stdexcept>
namespace parking
{
    class DomainError : public std::runtime_error
    {
    public:
        using std::runtime_error::runtime_error; // kế thùa constructor, không viết lại
    };
} // namespace parking

#endif //PARKING_DOMAIN_DOMAINERROR_H