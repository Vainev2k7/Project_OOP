// Cùng dữ liệu với tests/test_quy_fee.cpp.
namespace Parking.Translation.Tests;

public sealed class FeeScheduleTests
{
    private static readonly FeeSchedule Fee = new(new FeeScheduleSpec());

    private static DateTime At(int day, int h, int m = 0, int s = 0) => new(2026, 12, day, h, m, s);

    [Fact]
    public void Defaults_MatchReadme()
    {
        Assert.Equal(1, Fee.Version);
        Assert.Equal(1000, Fee.TicketFeeFor(VehicleType.Bicycle).Vnd);
        Assert.Equal(4000, Fee.TicketFeeFor(VehicleType.Motorbike).Vnd);
        Assert.Equal(20000, Fee.TicketFeeFor(VehicleType.Car).Vnd);
        Assert.Equal(50000, Fee.MonthlyFee.Vnd);
        Assert.Equal(50000, Fee.OvernightFee.Vnd);
        Assert.Equal(50000, Fee.LostCardPenalty.Vnd);
        Assert.Equal(20000, Fee.ReissueFee.Vnd);
    }

    [Fact]
    public void GateCloseBoundary()
    {
        Assert.True(Fee.IsEntryAllowed(At(16, 21, 59, 59)));
        Assert.True(Fee.IsEntryAllowed(At(16, 22)));
        Assert.False(Fee.IsEntryAllowed(At(16, 22, 0, 1)));
        Assert.True(Fee.IsEntryAllowed(At(17, 0)));
    }

    [Fact]
    public void Overnights_MatchCpp()
    {
        DateTime entry = At(16, 21, 55);
        Assert.Equal(0, Fee.CountOvernights(entry, At(16, 22)));
        Assert.Equal(1, Fee.CountOvernights(entry, At(16, 22, 0, 1)));
        Assert.Equal(2, Fee.CountOvernights(entry, At(17, 22, 0, 1)));
        Assert.Equal(1, Fee.CountOvernights(At(16, 22), At(16, 22, 0, 1)));
        Assert.Equal(0, Fee.CountOvernights(entry, entry));
        Assert.Equal(3, Fee.CountOvernights(new DateTime(2024, 2, 27, 21, 0, 0), new DateTime(2024, 3, 1, 21, 0, 0)));
        Assert.Throws<DomainError>(() => Fee.CountOvernights(At(16, 22, 0, 1), entry));
    }

    [Fact]
    public void Invariant_And_ValueEquality()
    {
        Assert.Throws<DomainError>(() => new FeeSchedule(new FeeScheduleSpec { Version = 0 }));
        Assert.Throws<ArgumentNullException>(() => new FeeSchedule(null!));
        Assert.True(new FeeSchedule(new FeeScheduleSpec()) == Fee);
        Assert.Equal(Fee.GetHashCode(), new FeeSchedule(new FeeScheduleSpec()).GetHashCode());
        Assert.True(new FeeSchedule(new FeeScheduleSpec { Version = 2, MotorbikeFee = new Money(5000) }) != Fee);
    }
}
