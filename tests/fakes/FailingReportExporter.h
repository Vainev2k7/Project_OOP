#ifndef PARKING_TESTS_FAKES_FAILING_REPORT_EXPORTER_H
#define PARKING_TESTS_FAKES_FAILING_REPORT_EXPORTER_H

#include "domain/port/IReportExporter.h"
#include "infrastructure/IoError.h"

#include <string>
#include <utility>

namespace parking::fake {

// CAM KẾT:
// - Fake luôn ném IoError khi xuất báo cáo để kiểm chứng lỗi xuất không làm đổi sổ sách hay mốc ca.
class FailingReportExporter final : public parking::IReportExporter {
public:
    explicit FailingReportExporter(std::string message = "FailingReportExporter: lỗi xuất giả lập")
        : message_(std::move(message)) {}

    void exportReport(const parking::ShiftReportData&) override {
        ++attemptCount_;
        throw parking::infra::IoError(message_);
    }

    int attemptCount() const { return attemptCount_; }

private:
    std::string message_;
    int attemptCount_ = 0;
};

} // namespace parking::fake

#endif // PARKING_TESTS_FAKES_FAILING_REPORT_EXPORTER_H
