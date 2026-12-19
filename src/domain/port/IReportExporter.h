#ifndef PARKING_DOMAIN_I_REPORT_EXPORTER_H
#define PARKING_DOMAIN_I_REPORT_EXPORTER_H

#include "domain/value/ShiftReportData.h"

namespace parking {

// Hợp đồng: không sửa report; ném lỗi nếu xuất thất bại (không để tệp dở).
class IReportExporter {
public:
    virtual ~IReportExporter() = default;
    virtual void exportReport(const ShiftReportData& report) = 0;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_I_REPORT_EXPORTER_H
