#ifndef PARKING_DOMAIN_DATE_TIME_H
#define PARKING_DOMAIN_DATE_TIME_H

#include <cstdio>
#include <stdexcept>
#include <string>
#include <tuple>

namespace parking {

class DateTime {
public:
    DateTime(int year, int month, int day, int hour, int minute, int second)
        : year_(year), month_(month), day_(day),
          hour_(hour), minute_(minute), second_(second) {
        if (month_ < 1 || month_ > 12 || day_ < 1 || day_ > 31 ||
            hour_ < 0 || hour_ > 23 || minute_ < 0 || minute_ > 59 ||
            second_ < 0 || second_ > 59) {
            throw std::invalid_argument("DateTime: gia tri ngay gio khong hop le");
        }
    }

    std::string toString() const {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d",
                      year_, month_, day_, hour_, minute_, second_);
        return std::string(buf);
    }

    bool operator==(const DateTime& o) const { return asTuple() == o.asTuple(); }
    bool operator!=(const DateTime& o) const { return asTuple() != o.asTuple(); }
    bool operator<(const DateTime& o) const { return asTuple() < o.asTuple(); }      // Sử dụng tuple để so sánh thứ tự ưu tiên từ year->second.
    bool operator<=(const DateTime& o) const { return asTuple() <= o.asTuple(); }
    bool operator>(const DateTime& o) const { return asTuple() > o.asTuple(); }
    bool operator>=(const DateTime& o) const { return asTuple() >= o.asTuple(); }

private:
    std::tuple<int, int, int, int, int, int> asTuple() const {
        return {year_, month_, day_, hour_, minute_, second_};
    }

    int year_, month_, day_, hour_, minute_, second_;
};

} 

#endif 
