namespace Parking.Translation;

// Tương ứng parking::DomainError (C++): mọi vi phạm nghiệp vụ ném lỗi này.
public sealed class DomainException : Exception
{
    public DomainException(string message) : base(message) { }
}
