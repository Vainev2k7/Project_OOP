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
