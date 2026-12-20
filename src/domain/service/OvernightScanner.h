#ifndef PARKING_DOMAIN_OVERNIGHT_SCANNER_H
#define PARKING_DOMAIN_OVERNIGHT_SCANNER_H

#include <optional>
#include <string>
#include <vector>

#include "domain/common/Types.h"
#include "domain/value/DateTime.h"
#include "domain/value/LicensePlate.h"

namespace parking {

    class SessionRegistry;

    // TODO(merge): đối chiếu lại tên trường OvernightItem khi ghép ParkingLot và ConsoleUI.
    struct OvernightItem {
        SessionId                   sessionId;
        VehicleType                 vehicleType;
        ZoneType                    zoneType;
        CardKind                    cardKind;
        std::string                 cardCode;
        std::optional<LicensePlate> plate;
        DateTime                    entryTime;
        int                         nights;
    };

    // Cam kết (P1):
    // - Chỉ đọc qua const SessionRegistry& (không sở hữu, không sửa dữ liệu);
    // - Chỉ liệt kê các lượt Open có overnightCount(at) > 0;
    // - Bị hủy trước sessions_ theo thứ tự khai báo thành viên trong ParkingLot.
    class OvernightScanner {
    public:
        explicit OvernightScanner(const SessionRegistry& sessions);

        std::vector<OvernightItem> scan(const DateTime& at) const;

    private:
        const SessionRegistry& sessions_;
    };

}  // namespace parking

#endif  // PARKING_DOMAIN_OVERNIGHT_SCANNER_H