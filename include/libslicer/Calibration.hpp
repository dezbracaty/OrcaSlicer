#pragma once

#include "Library.hpp"

namespace libslicer {

// Orca's CalibMode names and numeric values. Auto_PA_Line is reserved for
// source compatibility and is not implemented by this manual API.
enum class CalibMode : int {
    Calib_None               = 0,
    Calib_PA_Line            = 1,
    Calib_PA_Pattern         = 2,
    Calib_PA_Tower           = 3,
    Calib_Auto_PA_Line       = 4,
    Calib_Flow_Rate          = 5,
    Calib_Temp_Tower         = 6,
    Calib_Vol_speed_Tower    = 7,
    Calib_VFA_Tower          = 8,
    Calib_Retraction_tower   = 9,
    Calib_Input_shaping_freq = 10,
    Calib_Input_shaping_damp = 11,
    Calib_Cornering          = 12,
    // SDK entry for Orca's handy model, which has no original CalibMode.
    Calib_Tolerance_Model = 13,
    Calib_Fiber_Landing = 14,
    Calib_Fiber_Temperature = 15,
    Calib_Fiber_Turn_Radius = 16,
    Calib_Fiber_Turn_Flow = 17,
    Calib_Fiber_Closed_Loop = 18,
    Calib_Fiber_VFA = 19,
    Calib_Fiber_Finish_Extension = 20
};

struct CalibrationEntry {
    std::string id;
    CalibMode initial_mode;
    std::string label;
    std::string group;
    std::string guidance;
    std::string guide_slug;
    std::string sample_label;
};

LIBSLICER_API std::vector<CalibrationEntry> calibration_catalog();
LIBSLICER_API CalibrationEntry calibration_entry(CalibMode mode);

enum class FiberLandingParameter { Height, Length, Speed, ExtraPrefeed };
struct FiberLandingValues {
    double height_mm{0}, length_mm{0}, speed_mm_s{0}, extra_prefeed_mm{0};
};
struct FiberLandingSweep {
    FiberLandingParameter parameter{FiberLandingParameter::Length};
    FiberLandingValues fixed;
    double start{0}, end{0}, step{0};
    std::optional<double> trial_spacing_mm; // Center-to-center spacing, or automatic when omitted.
};
struct FiberTemperatureSweep {
    int start_c{0}, end_c{0}, step_c{0};
};
struct FiberTurnSweep {
    // Descending radius in mm, or ascending commanded feed in percent.
    double start{0}, end{0}, step{0};
    double radius_mm{0}; // Fixed radius for the feed sweep.
    std::optional<double> pitch_mm; // Parallel-leg center distance for the feed sweep.
    double group_spacing_mm{3}; // Clearance between radius groups' fiber footprints.
};
struct FiberVfaSweep {
    double radius_mm{3}, start_speed_mm_s{6}, end_speed_mm_s{14}, step_speed_mm_s{2}, band_height_mm{1};
    bool alternate_layers{true};
};
struct FiberCalibrationInput {
    std::size_t base_filament_slot{0}, fiber_filament_slot{0};
    FiberLandingSweep sweep; // Finish-extension mode uses only start/end/step, in mm.
    std::optional<FiberTemperatureSweep> temperature;
    std::optional<FiberTurnSweep> turn;
    std::optional<FiberVfaSweep> vfa;
};
struct FiberCalibrationSample {
    std::size_t id{0};
    double value{0};
    std::string unit;
    FiberLandingValues landing;
    ToolpathPoint start_mm, end_mm;
    std::optional<double> process_value; // For turn results, in the native preset unit.
};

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

// Values passed by the original calib_dlg.cpp to Plater. Units and sampling
// are the original per-mode units; the adapter never rounds or clamps them.
struct PressureAdvanceCalibrationTarget
{
    std::size_t material_slot{0}, logical_extruder{0}, physical_tool{0};
};

struct CalibrationRequest
{
    ConfigSnapshot config;
    CalibMode mode{libslicer::CalibMode::Calib_None};
    int extruder_id{0};
    double start{0}, end{0}, step{0};
    bool print_numbers{true};
    double freqStartX{0}, freqEndX{0}, freqStartY{0}, freqEndY{0};
    int test_model{0};
    std::string shaper_type;
    // Original ParseStringValues reads positive integers for batch inputs.
    std::vector<int> accelerations, speeds;
    // Plater::calib_flowrate arguments. pass is 1 or 2 in both modes.
    bool flow_linear{false};
    int flow_pass{1};
    enum class FlowPattern { ArchimedeanChords, Monotonic };
    FlowPattern flow_pattern{FlowPattern::ArchimedeanChords};
    // Zero-based material slot, resolved through the captured tool mapping.
    // Only Calib_Flow_Rate uses this field; extruder_id keeps its original meaning.
    std::size_t flow_filament_slot{0};
    std::optional<FiberCalibrationInput> fiber;
    // Captured zero-based material and tool identities for the manual PA modes.
    // An omitted target preserves the default thermoplastic material selection.
    std::optional<PressureAdvanceCalibrationTarget> pa_target;
};

// GUI-independent state of the original calib_dlg.cpp parameter forms. Values
// remain text while editing (including incomplete input). Existing SettingItem
// describes choices, units, visibility and enabled state; labels are source
// strings for the host's translation system. config is an immutable snapshot.
struct CalibrationParameters
{
    ConfigSnapshot config;
    CalibMode mode{CalibMode::Calib_None};
    std::vector<SettingItem> fields;
    std::vector<SliceDiagnostic> diagnostics;
    bool can_refine{false};
    std::size_t fiber_sample_count{0};
    std::optional<std::size_t> fiber_base_filament_slot;
    std::optional<std::size_t> fiber_filament_slot;
};
struct CalibrationValidationResult
{
    bool success{false};
    CalibrationRequest request;
    std::vector<SliceDiagnostic> diagnostics;
    explicit operator bool() const noexcept { return success; }
};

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

struct FlowCalibrationSample
{
    std::string label;
    double baseline_flow_ratio{0};
    double calibrated_flow_ratio{0};
};
struct CalibrationFlowResult
{
    bool success{false};
    std::vector<std::pair<std::string, std::string>> config_patch;
    std::vector<SliceDiagnostic> diagnostics;
    std::size_t logical_extruder_index{0};
    std::size_t physical_tool_index{0};
    double nozzle_diameter_mm{0};
    explicit operator bool() const noexcept { return success; }
};
struct CalibrationObject
{
    SliceObjectInput geometry;
    std::vector<std::pair<std::string, std::string>> object_config;
    std::vector<std::vector<std::pair<std::string, std::string>>> volume_config;
    std::optional<FlowCalibrationSample> flow_sample;
};
struct CalibrationLayerCode
{
    double print_z{0};
    std::string gcode;
};
struct CalibrationPlate
{
    std::size_t index{0};
    ConfigSnapshot config;
    std::vector<CalibrationObject> objects;
    std::vector<CalibrationLayerCode> custom_gcodes;
    std::vector<FiberCalibrationSample> fiber_samples;
};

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
struct CalibrationOutputOptions
{
    std::string output_gcode_path;
    bool generate_preview{true};
    bool generate_gcode_3mf{false};
    std::string output_gcode_3mf_path;
};
} // namespace libslicer
