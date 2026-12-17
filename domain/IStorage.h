#ifndef PARKING_DOMAIN_I_STORAGE_H
#define PARKING_DOMAIN_I_STORAGE_H

#include <optional>
#include <string>

namespace parking {

// Cam ket (MC2 & D3):
// - Interface thuan o tang Domain Core, khong chua thu vien I/O hay filesystem.
// - appendEvent: ghi noi mot ban ghi su kien (1 dong logic: khong rong, khong chua '\n' hoac '\r').
//   Nem std::invalid_argument neu du lieu sai; nem std::runtime_error neu loi I/O va giu nguyen du lieu cu.
// - saveSnapshot: luu ban chup trang thai theo co che thay the an toan (khong de lai tep ghi do).
//   Nem std::runtime_error neu loi I/O va giu nguyen ban chup hop le truoc do (neu co).
// - loadSnapshot: tra ve std::nullopt neu chua co ban chup; tra ve chuoi du lieu neu ton tai;
//   nem std::runtime_error neu tep ton tai nhung khong doc duoc.
class IStorage {
public:
    virtual ~IStorage() = default;

    virtual void appendEvent(const std::string& eventRecord) = 0;
    virtual void saveSnapshot(const std::string& snapshotData) = 0;
    virtual std::optional<std::string> loadSnapshot() const = 0;

protected:
    // Ngan object slicing qua tham chieu/con tro lop co so nhung van giu Rule of Zero cho lop con
    IStorage() = default;
    IStorage(const IStorage&) = default;
    IStorage& operator=(const IStorage&) = default;
    IStorage(IStorage&&) = default;
    IStorage& operator=(IStorage&&) = default;
};

} 

#endif 