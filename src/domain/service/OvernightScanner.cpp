#include "domain/service/OvernightScanner.h"

#include "domain/entity/ParkingSession.h"
#include "domain/entity/SessionRegistry.h"

namespace parking {

    OvernightScanner::OvernightScanner(const SessionRegistry& sessions)
        : sessions_(sessions) {
    }

    std::vector<OvernightItem> OvernightScanner::scan(const DateTime& at) const {
        std::vector<OvernightItem> result;
        for (const ParkingSession* session : sessions_.openSessions()) {
            const int nights = session->overnightCount(at);
            if (nights > 0) {
                result.push_back(OvernightItem{
                    session->id(),
                    session->vehicleType(),
                    session->zoneType(),
                    session->cardKind(),
                    session->cardCode(),
                    session->plate(),
                    session->entryTime(),
                    nights
                    });
            }
        }
        return result;
    }

}  // namespace parking