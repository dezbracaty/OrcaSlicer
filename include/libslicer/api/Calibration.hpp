#pragma once

#include <libslicer/types/Calibration.hpp>

namespace libslicer {

LIBSLICER_API std::vector<CalibrationEntry> calibration_catalog();
LIBSLICER_API CalibrationEntry calibration_entry(CalibMode mode);

inline bool is_fiber_turn_calibration(CalibMode mode) noexcept
{
    return mode == CalibMode::Calib_Fiber_Turn_Radius || mode == CalibMode::Calib_Fiber_Turn_Flow;
}

inline bool is_fiber_calibration(CalibMode mode) noexcept
{
    return mode == CalibMode::Calib_Fiber_Landing || mode == CalibMode::Calib_Fiber_Temperature ||
           is_fiber_turn_calibration(mode) || mode == CalibMode::Calib_Fiber_Closed_Loop || mode == CalibMode::Calib_Fiber_VFA ||
           mode == CalibMode::Calib_Fiber_Finish_Extension;
}

// Defaults and optional saved text values, without simulating edit events.
// Throws invalid_argument for unsupported modes, unknown fields or config.
LIBSLICER_API CalibrationParameters calibration_parameters(
    CalibMode mode, const ConfigSnapshot& config,
    const std::vector<std::pair<std::string, std::string>>& values = {});
// Change one field, performing Orca's PA reset, material shortcut or RRF
// linkage. focus_out applies only the original temperature kill-focus rule;
// prepare_calibration never applies that rule implicitly. "next_pass" advances
// an eligible flow form to its corresponding refinement pass.
LIBSLICER_API CalibrationParameters update_calibration_parameters(
    CalibrationParameters parameters, std::string_view key,
    std::string_view value, bool focus_out = false);
// Parses text and uses the same dialog_parameters validation as native task
// preparation. Invalid user input is returned as diagnostics, not an exception.
LIBSLICER_API CalibrationValidationResult validate_calibration_parameters(
    const CalibrationParameters& parameters);

// Owns the source Plater host and all of its prepared plates. Multiple plates
// are retained, exactly as produced by the original PA Pattern arranger.
class LIBSLICER_API CalibrationTask final
{
public:
    ~CalibrationTask();
    CalibrationTask(const CalibrationTask&)            = delete;
    CalibrationTask& operator=(const CalibrationTask&) = delete;
    const std::vector<CalibrationPlate>& plates() const noexcept;
    const CalibrationRequest& request() const noexcept;
    // Read-only, task-local public object indices (after instance expansion).
    // Patch is based on request().config; consumers must check its revision
    // atomically before applying. This never changes active configuration.
    CalibrationFlowResult flow_result(std::size_t plate_index, std::size_t object_index) const;

private:
    CalibrationTask();
    class Impl;
    std::unique_ptr<Impl> impl_;
    friend class Library;
};
struct CalibrationPrepareResult
{
    bool success{false}, cancelled{false};
    std::unique_ptr<CalibrationTask> task;
    std::vector<SliceDiagnostic> diagnostics;
    explicit operator bool() const noexcept { return success; }
};

} // namespace libslicer
