#ifndef PARKING_TESTS_FAKES_MEMORY_REPORT_EXPORTER_H
#define PARKING_TESTS_FAKES_MEMORY_REPORT_EXPORTER_H

#include "domain/port/IReportExporter.h"

#include <vector>

namespace parking::fake {

// CAM KẾT:
// - Fake lưu lại toàn bộ ShiftReportData đã xuất trên RAM để kiểm chứng trong unit test.
class MemoryReportExporter final : public parking::IReportExporter {
public:
    void exportReport(const parking::ShiftReportData& data) override {
        exported_.push_back(data);
    }

    const std::vector<parking::ShiftReportData>& exported() const { return exported_; }
    void clear() { exported_.clear(); }

private:
    std::vector<parking::ShiftReportData> exported_;
};

} // namespace parking::fake

#endif // PARKING_TESTS_FAKES_MEMORY_REPORT_EXPORTER_H
