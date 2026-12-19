<<<<<<< HEAD
#ifndef PARKING_DOMAIN_PORT_I_REPORT_EXPORTER_H
#define PARKING_DOMAIN_PORT_I_REPORT_EXPORTER_H

#include "domain/value/ShiftReportData.h"

namespace parking {

// CAM KẾT:
// - Interface thuần ở tầng Domain Core để xuất báo cáo ca đa định dạng.
// - Không thay đổi trạng thái nghiệp vụ hay mốc ca; nếu lỗi I/O thì ném infra::IoError.
class IReportExporter {
public:
    virtual ~IReportExporter() = default;

    virtual void exportReport(const ShiftReportData& data) = 0;

protected:
    IReportExporter() = default;
    IReportExporter(const IReportExporter&) = default;
    IReportExporter& operator=(const IReportExporter&) = default;
    IReportExporter(IReportExporter&&) = default;
    IReportExporter& operator=(IReportExporter&&) = default;
};

} // namespace parking

#endif // PARKING_DOMAIN_PORT_I_REPORT_EXPORTER_H
=======
#ifndef PARKING_DOMAIN_IREPORTEXPORTER_H
#define PARKING_DOMAIN_IREPORTEXPORTER_H

#include <string>

namespace parking {

// Port: xuất báo cáo bàn giao ca (YC3 - Phong). Sẽ đổi tham số thành ShiftReportData.
class IReportExporter {
public:
    virtual ~IReportExporter() = default;
    virtual void exportReport(const std::string& content) = 0;
};

}  // namespace parking

#endif
>>>>>>> group/main
