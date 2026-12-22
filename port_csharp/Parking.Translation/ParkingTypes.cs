namespace Parking.Translation;

/// <summary>
/// Các kiểu enum nghiệp vụ nền dùng chung giữa bản C++17 và bản dịch C# (.NET 8).
/// </summary>
public enum VehicleType
{
    Bicycle = 0,
    Motorbike = 1,
    Car = 2
}

public enum ZoneType
{
    Bicycle = 0,
    Motorbike = 1,
    Car = 2
}

public enum CardKind
{
    Ticket = 0,
    MonthlyPass = 1
}

public enum ExitReason
{
    Normal = 0,
    LostTicketCard = 1,
    LostMonthlyPassInLot = 2,
    PlateTypo = 3
}
