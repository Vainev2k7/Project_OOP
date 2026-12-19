#ifndef PARKING_DOMAIN_ISTORAGE_H
#define PARKING_DOMAIN_ISTORAGE_H

#include <optional>
#include <string>

namespace parking {

// Port: lưu trữ. Chỉ cung cấp dịch vụ, KHÔNG kiểm tra quy tắc nghiệp vụ.
// Phong chốt chữ ký chi tiết (LotSnapshotData, StorageEvent...) khi làm MC2.
// Lỗi I/O: ném parking::infra::IoError (định nghĩa ở infrastructure) - domain chỉ biết std::exception.
class IStorage {
public:
    virtual ~IStorage() = default;
    virtual void saveSnapshot(const std::string& data) = 0;
    virtual std::optional<std::string> loadSnapshot() = 0;
    virtual void appendEvent(const std::string& line) = 0;
};

}  // namespace parking

#endif
