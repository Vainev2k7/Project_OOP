#ifndef PARKING_DOMAIN_I_REPORT_EXPORTER_H
#define PARKING_DOMAIN_I_REPORT_EXPORTER_H

#include "ShiftReportData.h"

namespace parking {

class IReportExporter {
public:
    virtual ~IReportExporter() = default; //Ưu tiên hủy lớp con trước rời mới hủy lớp cơ sở
    
    virtual void exportReport(const ShiftReportData& data) = 0; // Điều hướng đúng hàm con để giúp việc fake để test
};

} 

#endif 
