namespace Parking.Translation;

/// <summary>
/// CAM KẾT: Ngoại lệ nghiệp vụ tương đương parking::DomainError ở C++17.
/// Mọi vi phạm bất biến ở tầng Domain trong bản dịch C# đều ném DomainError.
/// </summary>
public sealed class DomainError : Exception
{
    public DomainError(string message) : base(message)
    {
        if (string.IsNullOrWhiteSpace(message))
        {
            throw new ArgumentException("Thông báo lỗi DomainError không được rỗng.", nameof(message));
        }
    }
}
