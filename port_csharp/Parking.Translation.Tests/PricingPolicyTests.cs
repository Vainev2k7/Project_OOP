namespace Parking.Translation.Tests;

public sealed class PricingPolicyTests
{
    [Theory]
    [InlineData(VehicleType.Bicycle, 1000)]
    [InlineData(VehicleType.Motorbike, 4000)]
    [InlineData(VehicleType.Car, 20000)]
    public void Ticket_ChargesByVehicleType(VehicleType type, long expected)
    {
        IPricingPolicy policy = new TicketPricingPolicy();
        var entry = new DateTime(2026, 12, 16, 8, 0, 0);
        var context = new PricingContext(type, entry, entry.AddHours(2), new FeeSchedule(new FeeScheduleSpec()));
        Assert.Equal("ticket", policy.Key);
        Assert.Equal(expected, policy.BaseFee(context).Vnd);
    }

    [Fact]
    public void NullInputs_AreRejected()
    {
        Assert.Throws<ArgumentNullException>(() => new PricingContext(VehicleType.Car, default, default, null!));
        Assert.Throws<ArgumentNullException>(() => new TicketPricingPolicy().BaseFee(null!));
    }
}
