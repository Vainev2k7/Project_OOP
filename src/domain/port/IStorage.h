<<<<<<< HEAD
#ifndef PARKING_DOMAIN_PORT_I_STORAGE_H
#define PARKING_DOMAIN_PORT_I_STORAGE_H
=======
#ifndef PARKING_DOMAIN_ISTORAGE_H
#define PARKING_DOMAIN_ISTORAGE_H
>>>>>>> group/main

#include <optional>
#include <string>

namespace parking {

<<<<<<< HEAD
// CAM KẾT:
// - Interface thuần ở tầng Domain Core, không chứa thư viện I/O hay filesystem.
// - appendEvent: ghi nối 1 dòng sự kiện (không rỗng, không chứa '\n' hoặc '\r').
//   Ném DomainError nếu dữ liệu sai; ném infra::IoError nếu lỗi I/O và giữ nguyên dữ liệu cũ.
// - saveSnapshot: lưu bản chụp nguyên tử (không để lại tệp ghi dở).
// - loadSnapshot: trả về std::nullopt nếu chưa có bản chụp; trả về chuỗi nếu tồn tại.
class IStorage {
public:
    virtual ~IStorage() = default;

    virtual void appendEvent(const std::string& eventRecord) = 0;
    virtual void saveSnapshot(const std::string& snapshotData) = 0;
    virtual std::optional<std::string> loadSnapshot() const = 0;

protected:
    IStorage() = default;
    IStorage(const IStorage&) = default;
    IStorage& operator=(const IStorage&) = default;
    IStorage(IStorage&&) = default;
    IStorage& operator=(IStorage&&) = default;
};

} // namespace parking

#endif // PARKING_DOMAIN_PORT_I_STORAGE_H
=======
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
>>>>>>> group/main
