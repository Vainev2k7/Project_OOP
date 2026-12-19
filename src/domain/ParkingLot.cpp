#include "domain/ParkingLot.h"

namespace parking {

ParkingLot::ParkingLot(IClock& clock, IStorage& storage, INotifier& notifier)
    : clock_(clock), storage_(storage), notifier_(notifier) {}

}  // namespace parking
