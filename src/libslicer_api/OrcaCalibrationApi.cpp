#include "OrcaCalibrationInternal.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <iterator>
#include <locale>
#include <sstream>
#include <iomanip>

namespace libslicer {
namespace {
using M = CalibMode;
struct CalibrationRow {
    M mode;
    const char* id;
    const char* label;
    const char* group;
    int menu_order;
    const char* guidance;
    const char* guide_slug;
    const char* sample_label;
};

constexpr CalibrationRow calibration_rows[] = {
    {M::Calib_PA_Line, "", "Pressure Advance · PA Line", "", 0, "Observe the evenly extruded lines and read the corresponding PA value.", "pressure_advance_calib", ""},
    {M::Calib_PA_Pattern, "", "Pressure Advance · PA Pattern", "", 0, "Observe corners at different speeds and accelerations. Leave batch lists empty to use the original defaults.", "pressure_advance_calib", ""},
    {M::Calib_PA_Tower, "calibration.pa", "Pressure Advance", "", 30, "Observe the tower corners and extrusion changes to read PA at the corresponding height.", "pressure_advance_calib", ""},
    {M::Calib_Flow_Rate, "calibration.flow", "Flow Ratio", "", 40, "Observe the top surfaces and select the sample with even lines and a smooth surface.", "flow_ratio_calib", ""},
    {M::Calib_Temp_Tower, "calibration.temperature", "Temperature", "", 10, "Test from high to low temperature. The material shortcut changes the test range only.", "temp_calib", ""},
    {M::Calib_Vol_speed_Tower, "calibration.volumetric", "Max Volumetric Speed", "", 20, "The step is the original volumetric flow increase per millimeter of tower height.", "volumetric_speed_calib", ""},
    {M::Calib_VFA_Tower, "calibration.vfa", "VFA", "", 90, "Observe the speed range with visible or smooth surface patterns.", "vfa_calib", ""},
    {M::Calib_Retraction_tower, "calibration.retraction", "Retraction", "", 50, "Observe stringing at different retraction values.", "retraction_calib", ""},
    {M::Calib_Input_shaping_freq, "calibration.frequency", "Frequency", "Input Shaping", 70, "Observe X/Y ringing. Apply and save device parameters in device settings.", "input_shaping_calib", ""},
    {M::Calib_Input_shaping_damp, "calibration.damping", "Damping", "Input Shaping", 80, "Observe damping at fixed frequency. Apply and save device parameters in device settings.", "input_shaping_calib", ""},
    {M::Calib_Cornering, "calibration.cornering", "Cornering", "", 60, "Cornering units and ranges follow the current firmware and junction deviation configuration.", "cornering_calib", ""},
    {M::Calib_Tolerance_Model, "calibration.tolerance", "Tolerance Test Model", "", 100, "Load the original Orca tolerance model and record the fit observations.", "calibration_guide", ""},
    {M::Calib_Fiber_Landing, "calibration.fiber.landing", "Fiber landing calibration", "Fiber Calibration", 110, "", "", "%1 fiber test lines"},
    {M::Calib_Fiber_Temperature, "calibration.fiber.temperature", "Fiber temperature calibration", "Fiber Calibration", 120, "", "", "%1 fiber test lines"},
    {M::Calib_Fiber_Turn_Radius, "calibration.fiber.turn_radius", "Minimum bend radius calibration", "Fiber Calibration", 130, "Each test line has one 180-degree semicircle. Group spacing is measured between the outer edges of neighboring fiber lines.", "", "%1 fiber test lines"},
    {M::Calib_Fiber_Turn_Flow, "calibration.fiber.turn_flow", "Turn flow calibration", "Fiber Calibration", 140, "Use a verified radius. 100% is the baseline feed; the multiplier applies to active deposition on the two arcs.", "", "%1 fiber test lines"},
    {M::Calib_Fiber_Closed_Loop, "calibration.fiber.closed_loop", "Fiber closed-loop calibration", "Fiber Calibration", 150, "Each radius is deposited as one independent loop. Numbers mark the radius and arrows point to the landing and closure seam.", "", "%1 loops"},
    {M::Calib_Fiber_VFA, "calibration.fiber.vfa", "Five-Arm Fiber VFA", "Fiber Calibration", 160, "Each band uses a fixed return radius and a single closed path per layer. Alternating layers switch between base and fiber.", "", "%1 fiber deposition layers"},
    {M::Calib_Fiber_Finish_Extension, "calibration.fiber.finish_extension", "Fiber finish extension calibration", "Fiber Calibration", 170, "Compare independent equal-length fiber lines with different non-depositing finish travel.", "", "%1 fiber test lines"},
};
}

std::vector<CalibrationEntry> calibration_catalog()
{
    std::vector<CalibrationRow> rows;
    for (const auto& row : calibration_rows)
        if (*row.id) rows.push_back(row);
    std::sort(rows.begin(), rows.end(), [](const auto& a, const auto& b) {
        return a.menu_order < b.menu_order;
    });
    std::vector<CalibrationEntry> entries;
    for (const auto& row : rows)
        entries.push_back({row.id, row.mode, row.label, row.group, row.guidance, row.guide_slug, row.sample_label});
    return entries;
}

CalibrationEntry calibration_entry(CalibMode mode)
{
    for (const auto& row : calibration_rows)
        if (row.mode == mode)
            return {row.id, row.mode, row.label, row.group, row.guidance, row.guide_slug, row.sample_label};
    throw std::invalid_argument("Unknown calibration mode");
}

std::vector<CalibMode> registered_calibration_modes()
{
    std::vector<CalibMode> modes;
    for (const auto& row : calibration_rows)
        modes.push_back(row.mode);
    return modes;
}

// Keep public names and ordinals aligned with the original core enum.
static_assert(static_cast<int>(CalibMode::Calib_None) == static_cast<int>(Slic3r::CalibMode::Calib_None));
static_assert(static_cast<int>(CalibMode::Calib_PA_Line) == static_cast<int>(Slic3r::CalibMode::Calib_PA_Line));
static_assert(static_cast<int>(CalibMode::Calib_PA_Pattern) == static_cast<int>(Slic3r::CalibMode::Calib_PA_Pattern));
static_assert(static_cast<int>(CalibMode::Calib_PA_Tower) == static_cast<int>(Slic3r::CalibMode::Calib_PA_Tower));
static_assert(static_cast<int>(CalibMode::Calib_Auto_PA_Line) == static_cast<int>(Slic3r::CalibMode::Calib_Auto_PA_Line));
static_assert(static_cast<int>(CalibMode::Calib_Flow_Rate) == static_cast<int>(Slic3r::CalibMode::Calib_Flow_Rate));
static_assert(static_cast<int>(CalibMode::Calib_Temp_Tower) == static_cast<int>(Slic3r::CalibMode::Calib_Temp_Tower));
static_assert(static_cast<int>(CalibMode::Calib_Vol_speed_Tower) == static_cast<int>(Slic3r::CalibMode::Calib_Vol_speed_Tower));
static_assert(static_cast<int>(CalibMode::Calib_VFA_Tower) == static_cast<int>(Slic3r::CalibMode::Calib_VFA_Tower));
static_assert(static_cast<int>(CalibMode::Calib_Retraction_tower) == static_cast<int>(Slic3r::CalibMode::Calib_Retraction_tower));
static_assert(static_cast<int>(CalibMode::Calib_Input_shaping_freq) == static_cast<int>(Slic3r::CalibMode::Calib_Input_shaping_freq));
static_assert(static_cast<int>(CalibMode::Calib_Input_shaping_damp) == static_cast<int>(Slic3r::CalibMode::Calib_Input_shaping_damp));
static_assert(static_cast<int>(CalibMode::Calib_Cornering) == static_cast<int>(Slic3r::CalibMode::Calib_Cornering));
CalibrationTask::CalibrationTask() : impl_(std::make_unique<Impl>()) {}
CalibrationTask::~CalibrationTask() = default;
const std::vector<CalibrationPlate>& CalibrationTask::plates() const noexcept { return impl_->plates; }
const CalibrationRequest& CalibrationTask::request() const noexcept { return impl_->request; }

namespace orca {
using namespace Slic3r;
static void check(bool valid, const char* message)
{
    if (!valid)
        throw std::invalid_argument(message);
}

// Tab.cpp::input_shaper_types_for_flavor at the same revision as Plater.
static std::vector<InputShaperType> input_shaper_types_for_flavor(GCodeFlavor flavor)
{
    switch (flavor) {
    case gcfKlipper:
        return {InputShaperType::Default, InputShaperType::ZV,        InputShaperType::MZV,         InputShaperType::ZVD,
                InputShaperType::EI,      InputShaperType::TwoHumpEI, InputShaperType::ThreeHumpEI, InputShaperType::Disable};
    case gcfRepRapFirmware:
        return {InputShaperType::Default, InputShaperType::MZV, InputShaperType::ZVD, InputShaperType::ZVDD,   InputShaperType::ZVDDD,
                InputShaperType::EI2,     InputShaperType::EI3, InputShaperType::DAA, InputShaperType::Disable};
    case gcfMarlinFirmware: return {InputShaperType::ZV, InputShaperType::Disable};
    default: return {InputShaperType::Default, InputShaperType::Disable};
    }
}
Calib_Params dialog_parameters(const CalibrationRequest& request, const DynamicPrintConfig& config)
{
    Calib_Params p{};
    p.extruder_id   = request.extruder_id;
    p.start         = request.start;
    p.end           = request.end;
    p.step          = request.step;
    p.print_numbers = request.print_numbers;
    p.freqStartX    = request.freqStartX;
    p.freqEndX      = request.freqEndX;
    p.freqStartY    = request.freqStartY;
    p.freqEndY      = request.freqEndY;
    p.test_model    = request.test_model;
    p.shaper_type   = request.shaper_type;
    std::copy_if(request.accelerations.begin(), request.accelerations.end(), std::back_inserter(p.accelerations),
                 [](int value) { return value > 0; });
    std::copy_if(request.speeds.begin(), request.speeds.end(), std::back_inserter(p.speeds), [](int value) { return value > 0; });
    // The transport receives parsed numeric values. Reject nonnumeric payloads
    // before calling the source methods, as the original ToDouble/ToULong do.
    for (double value : {p.start, p.end, p.step, p.freqStartX, p.freqEndX, p.freqStartY, p.freqEndY})
        check(std::isfinite(value), "Calibration input is not a number");
    const auto flavor = config.option<ConfigOptionEnum<GCodeFlavor>>("gcode_flavor")->value;
    switch (request.mode) {
    case libslicer::CalibMode::Calib_PA_Line:
    case libslicer::CalibMode::Calib_PA_Pattern:
    case libslicer::CalibMode::Calib_PA_Tower: {
        // calib_dlg.cpp: PA_Calibration_Dlg::on_start, including the original
        // EPSILON-based minimum step and acceleration/speed input guard.
        check(!(p.start < 0 || p.step < 10 * EPSILON || p.end < p.start + p.step), "Invalid pressure advance range");
        if (!p.speeds.empty() && !p.accelerations.empty())
            check(*std::min_element(p.accelerations.begin(), p.accelerations.end()) > *std::max_element(p.speeds.begin(), p.speeds.end()),
                  "Acceleration values must be greater than speed values");
        p.mode = request.mode == libslicer::CalibMode::Calib_PA_Line    ? Slic3r::CalibMode::Calib_PA_Line :
                 request.mode == libslicer::CalibMode::Calib_PA_Pattern ? Slic3r::CalibMode::Calib_PA_Pattern :
                                                                          Slic3r::CalibMode::Calib_PA_Tower;
        const auto target = resolve_pa_target(config, request.pa_target
            ? std::optional<std::size_t>(request.pa_target->material_slot) : std::nullopt);
        if (request.pa_target && (target.logical_extruder != request.pa_target->logical_extruder ||
                                  target.physical_tool != request.pa_target->physical_tool))
            throw std::invalid_argument("Pressure advance material tool mapping changed");
        p.extruder_id = int(target.material_slot);
        break;
    }
    case libslicer::CalibMode::Calib_Temp_Tower:
        check(p.start >= 0 && p.end >= 0 && std::floor(p.start) == p.start && std::floor(p.end) == p.end,
              "Temperature input must be unsigned integers");
        check(!(p.start > 500 || p.end < 155 || p.end > p.start - 5), "Invalid temperature range");
        p.mode = Slic3r::CalibMode::Calib_Temp_Tower;
        break;
    case libslicer::CalibMode::Calib_Vol_speed_Tower:
        check(!(p.start <= 0 || p.step <= 0 || p.end < p.start + p.step), "Invalid volumetric speed range");
        p.mode = Slic3r::CalibMode::Calib_Vol_speed_Tower;
        break;
    case libslicer::CalibMode::Calib_VFA_Tower:
        check(!(p.start <= 10 || p.step <= 0 || p.end < p.start + p.step), "Invalid VFA range");
        p.mode = Slic3r::CalibMode::Calib_VFA_Tower;
        break;
    case libslicer::CalibMode::Calib_Retraction_tower:
        check(!(p.start < 0 || p.step <= 0 || p.end < p.start + p.step), "Invalid retraction range");
        p.mode = Slic3r::CalibMode::Calib_Retraction_tower;
        break;
    case libslicer::CalibMode::Calib_Input_shaping_freq:
        if (flavor == gcfRepRapFirmware) {
            p.freqStartY = p.freqStartX;
            p.freqEndY   = p.freqEndX;
        }
        check(!(p.freqStartX < 0 || p.freqEndX > 500 || p.freqStartY < 0 || p.freqEndY > 500 || p.freqStartX >= p.freqEndX ||
                p.freqStartY >= p.freqEndY),
              "Invalid input shaping frequency range");
        check(!(p.start < 0 || p.start >= 1), "Invalid damping factor");
        p.mode = Slic3r::CalibMode::Calib_Input_shaping_freq;
        break;
    case libslicer::CalibMode::Calib_Input_shaping_damp:
        if (flavor == gcfRepRapFirmware)
            p.freqStartY = p.freqStartX;
        check(!(p.freqStartX < 0 || p.freqStartX > 500 || p.freqStartY < 0 || p.freqStartY > 500), "Invalid input shaping frequency");
        check(!(p.start < 0 || p.end > 1 || p.start >= p.end), "Invalid damping range");
        p.mode = Slic3r::CalibMode::Calib_Input_shaping_damp;
        break;
    case libslicer::CalibMode::Calib_Cornering: {
        check(p.test_model >= 0 && p.test_model <= 2, "Unknown cornering model");
        const auto* jd       = config.option<ConfigOptionFloats>("machine_max_junction_deviation");
        const double max_end = flavor == gcfMarlinFirmware && jd && !jd->values.empty() && jd->values.front() > 0 ? .3 : 100.;
        check(!(p.start < 0 || p.end > max_end || p.start >= p.end), "Invalid cornering range");
        p.mode = Slic3r::CalibMode::Calib_Cornering;
        break;
    }
    case libslicer::CalibMode::Calib_Flow_Rate:
        resolve_flow_target(config, request.flow_filament_slot);
        check(request.flow_pass == 1 || request.flow_pass == 2, "Flow pass must be 1 or 2");
        check(request.flow_pattern == CalibrationRequest::FlowPattern::ArchimedeanChords ||
                  request.flow_pattern == CalibrationRequest::FlowPattern::Monotonic,
              "Unknown flow pattern");
        p.mode = Slic3r::CalibMode::Calib_None;
        break;
    case libslicer::CalibMode::Calib_Tolerance_Model: p.mode = Slic3r::CalibMode::Calib_None; break;
    default: throw std::invalid_argument("Choose an original calibration entry");
    }
    if (p.mode == Slic3r::CalibMode::Calib_Input_shaping_freq || p.mode == Slic3r::CalibMode::Calib_Input_shaping_damp) {
        check(p.test_model == 0 || p.test_model == 1, "Unknown input shaping model");
        const auto allowed = input_shaper_types_for_flavor(flavor);
        const auto* def    = print_config_def.get("input_shaping_type");
        if (p.shaper_type.empty())
            p.shaper_type = def->enum_values.at(static_cast<std::size_t>(allowed.front()));
        check(std::any_of(allowed.begin(), allowed.end(),
                          [&](auto type) {
                              return type != InputShaperType::Disable &&
                                     def->enum_values.at(static_cast<std::size_t>(type)) == p.shaper_type;
                          }),
              "Unknown calibration shaper type");
    }
    return p;
}

std::vector<SliceDiagnostic> calibration_warnings(const CalibrationRequest& request, const DynamicPrintConfig& config)
{
    if (request.mode == libslicer::CalibMode::Calib_Cornering) {
        const auto* jd = config.option<ConfigOptionFloats>("machine_max_junction_deviation");
        const bool use_jd = config.option<ConfigOptionEnum<GCodeFlavor>>("gcode_flavor")->value == gcfMarlinFirmware &&
                            jd && !jd->values.empty() && jd->values.front() > 0;
        if (request.end > (use_jd ? .25 : 20.))
            return {{"calibration_warning", "High cornering values may cause layer shifts", true}};
    }
    return {};
}

CalibrationPlate describe_plate(const Model& model, std::size_t index,
    const std::optional<FlowCalibrationTarget>& flow_target)
{
    CalibrationPlate plate;
    plate.index = index;
    for (const auto* object : model.objects) {
        for (const auto* instance : object->instances) {
            CalibrationObject result;
            result.geometry.name = object->name;
            if (flow_target) {
                if (object->name.rfind("flowrate_", 0) != 0 || object->name.size() <= 9)
                    throw std::invalid_argument("Flow resource has an unknown sample label");
                auto label = object->name.substr(9);
                if (label.front() == 'm') label.front() = '-';
                const auto* ratio = object->config.get().option<ConfigOptionFloat>("print_flow_ratio");
                if (!ratio) throw std::invalid_argument("Flow sample has no effective flow multiplier");
                result.flow_sample = FlowCalibrationSample{label, flow_target->baseline_flow_ratio,
                    flow_target->baseline_flow_ratio * ratio->value};
            }
            const auto matrix    = instance->get_matrix();
            for (int r = 0; r < 4; ++r)
                for (int c = 0; c < 4; ++c)
                    result.geometry.transform[r * 4 + c] = matrix(r, c);
            for (const auto& key : object->config.keys())
                result.object_config.emplace_back(key, object->config.get().option(key)->serialize());
            for (const auto* volume : object->volumes) {
                std::vector<std::pair<std::string, std::string>> settings;
                for (const auto& key : volume->config.keys())
                    settings.emplace_back(key, volume->config.get().option(key)->serialize());
                result.volume_config.push_back(std::move(settings));
                auto mesh = volume->mesh();
                mesh.transform(volume->get_matrix());
                SliceVolumeInput geometry;
                geometry.default_filament_slot = volume->extruder_id();
                if (volume->is_support_enforcer())
                    geometry.role = SliceVolumeRole::SupportEnforcer;
                else if (volume->is_support_blocker())
                    geometry.role = SliceVolumeRole::SupportBlocker;
                for (const auto& v : mesh.its.vertices)
                    geometry.vertices.push_back({v.x(), v.y(), v.z()});
                for (const auto& f : mesh.its.indices)
                    geometry.triangles.push_back(
                        {static_cast<std::uint32_t>(f.x()), static_cast<std::uint32_t>(f.y()), static_cast<std::uint32_t>(f.z())});
                result.geometry.volumes.push_back(std::move(geometry));
            }
            plate.objects.push_back(std::move(result));
        }
    }
    const auto code = model.plates_custom_gcodes.find(0);
    if (code != model.plates_custom_gcodes.end())
        for (const auto& layer : code->second.gcodes)
            plate.custom_gcodes.push_back({layer.print_z, layer.extra});
    return plate;
}
} // namespace orca

namespace {
using Slic3r::DynamicPrintConfig;
using Slic3r::GCodeFlavor;

DynamicPrintConfig parameter_config(const ConfigSnapshot& snapshot)
{
    if (!snapshot.valid()) throw std::invalid_argument("Calibration has no configuration");
    DynamicPrintConfig config;
    config.apply(Slic3r::FullPrintConfig::defaults());
    for (const auto& [key, value] : snapshot.values())
        if (Slic3r::print_config_def.get(key)) config.set_deserialize_strict(key, value);
    return config;
}
bool is_pa(CalibMode mode)
{
    return mode == CalibMode::Calib_PA_Line || mode == CalibMode::Calib_PA_Pattern || mode == CalibMode::Calib_PA_Tower;
}
SettingItem& field(CalibrationParameters& p, std::string_view key)
{
    const auto it = std::find_if(p.fields.begin(), p.fields.end(), [&](const auto& f) { return f.key == key; });
    if (it == p.fields.end()) throw std::invalid_argument("Unknown calibration parameter: " + std::string(key));
    return *it;
}
const SettingItem& field(const CalibrationParameters& p, std::string_view key)
{
    const auto it = std::find_if(p.fields.begin(), p.fields.end(), [&](const auto& f) { return f.key == key; });
    if (it == p.fields.end()) throw std::invalid_argument("Unknown calibration parameter: " + std::string(key));
    return *it;
}
template<class T> bool parse_number(const std::string& text, T& value)
{
    std::istringstream in(text);
    in.imbue(std::locale::classic());
    if (!(in >> value)) return false;
    in >> std::ws;
    return in.eof();
}
int choice(const CalibrationParameters& p, const char* key)
{
    int n = -1;
    return parse_number(field(p, key).value, n) ? n : -1;
}
void reset_pa(CalibrationParameters& p)
{
    const int method = choice(p, "pa_method"), extruder = choice(p, "extruder_type");
    if (method < 0 || method > 2 || extruder < 0 || extruder > 1) return;
    p.mode = method == 0 ? CalibMode::Calib_PA_Tower : method == 1 ? CalibMode::Calib_PA_Line : CalibMode::Calib_PA_Pattern;
    field(p, "start").value = "0";
    field(p, "end").value = extruder == 1 ? "1.0" : method == 2 ? "0.08" : "0.1";
    field(p, "step").value = extruder == 1 ? (method == 2 ? "0.05" : "0.02") : (method == 2 ? "0.005" : "0.002");
    field(p, "print_numbers").value = method == 0 ? "0" : "1";
}
void refresh_parameters(CalibrationParameters& p)
{
    const auto config = parameter_config(p.config);
    const auto flavor = config.option<Slic3r::ConfigOptionEnum<GCodeFlavor>>("gcode_flavor")->value;
    const auto* jd = config.option<Slic3r::ConfigOptionFloats>("machine_max_junction_deviation");
    const bool junction = flavor == Slic3r::gcfMarlinFirmware && jd && !jd->values.empty() && jd->values.front() > 0;
    const bool pa = is_pa(p.mode), flow = p.mode == CalibMode::Calib_Flow_Rate;
    const bool temp = p.mode == CalibMode::Calib_Temp_Tower, freq = p.mode == CalibMode::Calib_Input_shaping_freq;
    const bool damp = p.mode == CalibMode::Calib_Input_shaping_damp, corner = p.mode == CalibMode::Calib_Cornering;
    const bool shaping = freq || damp, rrf = flavor == Slic3r::gcfRepRapFirmware;
    for (auto& f : p.fields) { f.visible = false; f.enabled = true; f.read_only = false; }
    const auto show = [&](const char* key, bool enabled = true) {
        auto& f = field(p, key); f.visible = true; f.enabled = enabled; f.read_only = !enabled;
    };
    if (pa) {
        for (const char* key : {"pa_filament_slot", "extruder_type", "pa_method", "print_numbers"}) show(key);
        auto& material = field(p, "pa_filament_slot");
        material.enum_items.clear();
        const auto count = config.option<Slic3r::ConfigOptionFloats>("filament_diameter")->size();
        for (std::size_t i = 0; i < count; ++i) {
            try {
                orca::resolve_pa_target(config, i);
                material.enum_items.push_back({std::to_string(i), calibration_material_label(config, i, true)});
            } catch (const std::invalid_argument&) { /* Not a usable thermoplastic slot. */ }
        }
        if (material.value.empty() && !material.enum_items.empty())
            material.value = material.enum_items.front().value;
        material.read_only = material.enum_items.size() <= 1;
        auto& print = field(p, "print_numbers");
        print.enabled = p.mode == CalibMode::Calib_PA_Line; print.read_only = !print.enabled;
        if (!print.enabled) print.value = p.mode == CalibMode::Calib_PA_Pattern ? "1" : "0";
        if (p.mode == CalibMode::Calib_PA_Pattern) { show("accelerations"); show("speeds"); }
    }
    if (flow) {
        show("flow_type"); show("flow_pattern"); show("flow_filament_slot"); show("flow_baseline_ratio", false);
        auto& slots = field(p, "flow_filament_slot").enum_items;
        slots.clear();
        const auto count = config.option<Slic3r::ConfigOptionFloats>("filament_diameter")->values.size();
        for (std::size_t i = 0; i < count; ++i) slots.push_back({std::to_string(i), calibration_material_label(config, i)});
        auto& baseline = field(p, "flow_baseline_ratio").value;
        baseline.clear();
        const int slot = choice(p, "flow_filament_slot");
        if (slot >= 0) {
            try {
                const auto target = orca::resolve_flow_target(config, std::size_t(slot));
                std::ostringstream text; text.imbue(std::locale::classic()); text << std::setprecision(15) << target.baseline_flow_ratio;
                baseline = text.str();
            } catch (const std::exception&) { /* Preflight reports the actionable target diagnostic. */ }
        }
    }
    if (temp) { show("filament_type"); field(p, "step").value = "5"; }
    if (shaping || corner) show("test_model");
    auto& models = field(p, "test_model").enum_items;
    models = {{"0", "Ringing Tower"}, {"1", "Fast Tower"}};
    if (corner) models.push_back({"2", "SCV-V2"});
    if (shaping) {
        show("shaper_type");
        auto& shapers = field(p, "shaper_type").enum_items;
        shapers.clear();
        const auto* def = Slic3r::print_config_def.get("input_shaping_type");
        for (const auto type : orca::input_shaper_types_for_flavor(flavor))
            if (type != Slic3r::InputShaperType::Disable) {
                const auto& v = def->enum_values.at(static_cast<std::size_t>(type));
                shapers.push_back({v, v});
            }
        show("freqStartX"); show("freqStartY", !rrf);
        if (freq) { show("freqEndX"); show("freqEndY", !rrf); }
        field(p, "freqStartX").label = freq ? "X start frequency" : "X fixed frequency";
        field(p, "freqStartY").label = freq ? "Y start frequency" : "Y fixed frequency";
        if (rrf) {
            field(p, "freqStartY").value = field(p, "freqStartX").value;
            if (freq) field(p, "freqEndY").value = field(p, "freqEndX").value;
        }
    }
    if (!flow && p.mode != CalibMode::Calib_Tolerance_Model) {
        show("start"); if (!freq) show("end");
        if (!shaping && !corner) show("step", !temp);
    }
    const std::string unit = temp ? "℃" : p.mode == CalibMode::Calib_Vol_speed_Tower ? "mm³/s" :
        p.mode == CalibMode::Calib_Retraction_tower || (corner && junction) ? "mm" :
        p.mode == CalibMode::Calib_VFA_Tower || corner ? "mm/s" : "";
    for (const char* key : {"start", "end", "step"}) field(p, key).unit = unit;
    field(p, "start").label = pa ? "Start PA" : freq ? "Fixed damping" : damp ? "Start damping" : "Start value";
    field(p, "end").label = pa ? "End PA" : damp ? "End damping" : "End value";
    field(p, "step").label = pa ? "PA step" : "Step";
    field(p, "start").type = temp ? SettingType::Integer : SettingType::Float;
    field(p, "end").type = temp ? SettingType::Integer : SettingType::Float;
    field(p, "start").minimum = p.mode == CalibMode::Calib_VFA_Tower ? 10 : p.mode == CalibMode::Calib_Vol_speed_Tower ? 0 : temp ? 155 : 0;
    field(p, "start").maximum = temp ? std::optional<double>(500) : shaping ? std::optional<double>(1) : std::nullopt;
    field(p, "end").minimum = temp ? 155 : 0;
    field(p, "end").maximum = temp ? std::optional<double>(500) : damp ? std::optional<double>(1) :
        corner ? std::optional<double>(junction ? .3 : 100) : std::nullopt;
    field(p, "step").minimum = pa ? 10 * EPSILON : 0;
    p.can_refine = flow && (choice(p, "flow_type") == 0 || choice(p, "flow_type") == 2);
}
}

CalibrationParameters calibration_parameters(CalibMode mode, const ConfigSnapshot& config,
    const std::vector<std::pair<std::string, std::string>>& values)
{
    if (is_fiber_calibration(mode)) return fiber_calibration::parameters(mode, config, values);
    // Original dialog defaults, not CalibrationRequest's transport zero values.
    switch (mode) {
    case CalibMode::Calib_PA_Line: case CalibMode::Calib_PA_Pattern: case CalibMode::Calib_PA_Tower:
    case CalibMode::Calib_Flow_Rate: case CalibMode::Calib_Temp_Tower: case CalibMode::Calib_Vol_speed_Tower:
    case CalibMode::Calib_VFA_Tower: case CalibMode::Calib_Retraction_tower: case CalibMode::Calib_Input_shaping_freq:
    case CalibMode::Calib_Input_shaping_damp: case CalibMode::Calib_Cornering: case CalibMode::Calib_Tolerance_Model: break;
    default: throw std::invalid_argument("Choose an original calibration entry");
    }
    CalibrationParameters p;
    p.mode = mode; p.config = config;
    const auto add = [&](const char* key, const char* v, const char* label, SettingType type, const char* unit = "") {
        SettingItem f; f.key = key; f.value = v; f.label = label; f.type = type; f.unit = unit; p.fields.push_back(std::move(f));
    };
    const auto enumeration = [&](const char* key, const char* v, const char* label, std::vector<EnumItem> choices) {
        add(key, v, label, SettingType::Enum); p.fields.back().enum_items = std::move(choices);
    };
    if (is_pa(mode)) enumeration("pa_filament_slot", "", "Calibration filament", {});
    enumeration("extruder_type", "0", "Extruder type", {{"0", "DDE"}, {"1", "Bowden"}});
    enumeration("pa_method", mode == CalibMode::Calib_PA_Line ? "1" : mode == CalibMode::Calib_PA_Pattern ? "2" : "0", "Method",
        {{"0", "PA Tower"}, {"1", "PA Line"}, {"2", "PA Pattern"}});
    enumeration("flow_type", "2", "Calibration type", {{"0", "Pass 1"}, {"1", "Pass 2"}, {"2", "YOLO (Recommended)"}, {"3", "YOLO (Perfectionist)"}});
    enumeration("flow_pattern", "0", "Top surface pattern", {{"0", "Archimedean Chords"}, {"1", "Monotonic"}});
    enumeration("flow_filament_slot", "0", "Calibration material", {});
    add("flow_baseline_ratio", "", "Calibration flow baseline", SettingType::Float);
    enumeration("filament_type", "0", "Material temperature range", {{"0", "PLA"}, {"1", "ABS/ASA"}, {"2", "PETG"}, {"3", "PCTG"}, {"4", "TPU"}, {"5", "PA-CF"}, {"6", "PET-CF"}, {"7", "Custom"}});
    enumeration("test_model", "0", "Test model", {});
    enumeration("shaper_type", "", "Shaper type", {});
    for (const auto& spec : std::vector<std::pair<const char*, const char*>>{
        {"freqStartX", "X start frequency"}, {"freqEndX", "X end frequency"}, {"freqStartY", "Y start frequency"}, {"freqEndY", "Y end frequency"}}) {
        add(spec.first, "0", spec.second, SettingType::Float, "Hz");
        p.fields.back().minimum = 0; p.fields.back().maximum = 500;
    }
    add("start", "0", "Start value", SettingType::Float);
    add("end", "0", "End value", SettingType::Float);
    add("step", "0", "Step", SettingType::Float);
    add("accelerations", "", "Accelerations", SettingType::String, "mm/s²");
    add("speeds", "", "Speeds", SettingType::String, "mm/s");
    add("print_numbers", "1", "Print numbers", SettingType::Boolean);
    if (is_pa(mode)) reset_pa(p);
    const auto range = [&](const char* start, const char* end, const char* step) {
        field(p, "start").value = start; field(p, "end").value = end; field(p, "step").value = step;
    };
    if (mode == CalibMode::Calib_Temp_Tower) range("230", "190", "5");
    if (mode == CalibMode::Calib_Vol_speed_Tower) range("5", "20", "0.5");
    if (mode == CalibMode::Calib_VFA_Tower) range("40", "200", "10");
    if (mode == CalibMode::Calib_Retraction_tower) range("0", "2", "0.1");
    if (mode == CalibMode::Calib_Input_shaping_freq || mode == CalibMode::Calib_Input_shaping_damp) {
        const bool freq = mode == CalibMode::Calib_Input_shaping_freq;
        for (const char* key : {"freqStartX", "freqStartY"}) field(p, key).value = freq ? "15" : "30";
        if (freq) for (const char* key : {"freqEndX", "freqEndY"}) field(p, key).value = "110";
        field(p, "start").value = freq ? "0.15" : "0.00";
        if (!freq) field(p, "end").value = "0.40";
    }
    refresh_parameters(p);
    if (mode == CalibMode::Calib_Cornering) {
        const bool junction = field(p, "start").unit == "mm";
        range(junction ? "0.000" : "1.000", junction ? "0.250" : "15.000", "0");
    }
    const auto& shapers = field(p, "shaper_type").enum_items;
    if (!shapers.empty()) field(p, "shaper_type").value = shapers.front().value;
    for (auto& f : p.fields) f.default_value = f.value;
    for (const auto& [key, v] : values) field(p, key).value = v;
    if (is_pa(mode)) {
        const auto method = choice(p, "pa_method");
        if (method >= 0 && method <= 2)
            p.mode = method == 0 ? CalibMode::Calib_PA_Tower : method == 1 ? CalibMode::Calib_PA_Line : CalibMode::Calib_PA_Pattern;
    }
    refresh_parameters(p);
    return p;
}

CalibrationParameters update_calibration_parameters(CalibrationParameters p, std::string_view key, std::string_view value, bool focus_out)
{
    if (is_fiber_calibration(p.mode)) {
        std::vector<std::pair<std::string, std::string>> values;
        bool found = false;
        for (const auto& f : p.fields) {
            found |= f.key == key;
            values.emplace_back(f.key, f.key == key ? std::string(value) : f.value);
        }
        if (!found) throw std::invalid_argument("Unknown fiber calibration field");
        return fiber_calibration::parameters(p.mode, p.config, values);
    }
    p.diagnostics.clear();
    if (key == "next_pass") {
        if (!p.can_refine) throw std::invalid_argument("This flow pass has no refinement pass");
        field(p, "flow_type").value = choice(p, "flow_type") == 0 ? "1" : "3";
    } else {
        auto& f = field(p, key);
        const bool changed = f.value != value;
        f.value = std::string(value);
        if (changed && is_pa(p.mode) && (key == "extruder_type" || key == "pa_method")) reset_pa(p);
        if (changed && p.mode == CalibMode::Calib_Temp_Tower && key == "filament_type") {
            static constexpr int ranges[][2] = {{230,190},{270,230},{250,230},{280,240},{240,210},{320,280},{320,280},{230,190}};
            const int index = choice(p, "filament_type");
            if (index >= 0 && index < 8) {
                field(p, "start").value = std::to_string(ranges[index][0]);
                field(p, "end").value = std::to_string(ranges[index][1]);
            }
        }
        if (focus_out && p.mode == CalibMode::Calib_Temp_Tower && (key == "start" || key == "end")) {
            unsigned long temperature = 0;
            // ToULong rejects a minus sign. Do not alter incomplete/invalid text.
            if (f.value.find('-') == std::string::npos && parse_number(f.value, temperature)) {
                if (temperature > 500 || temperature < 155) {
                    p.diagnostics.push_back({"temperature_range", "Supported temperature range: 155-500 C", true});
                    temperature = std::clamp(temperature, 155ul, 500ul);
                }
                f.value = std::to_string((temperature / 5) * 5);
            }
        }
    }
    refresh_parameters(p);
    return p;
}

CalibrationValidationResult validate_calibration_parameters(const CalibrationParameters& p)
{
    if (is_fiber_calibration(p.mode)) return fiber_calibration::validate(p);
    CalibrationValidationResult result;
    std::string option_key;
    try {
        auto& r = result.request; r.mode = p.mode; r.config = p.config;
        for (const auto& f : p.fields) {
            if (!f.visible || f.type != SettingType::Enum) continue;
            if (std::none_of(f.enum_items.begin(), f.enum_items.end(), [&](const auto& v) { return v.value == f.value; })) {
                option_key = f.key;
                throw std::invalid_argument("Unknown calibration choice: " + f.label);
            }
        }
        const auto number = [&](const char* key, double& target) {
            option_key = key;
            if (!parse_number(field(p, key).value, target) || !std::isfinite(target))
                throw std::invalid_argument("Invalid numeric calibration input: " + field(p, key).label);
        };
        number("start", r.start); number("end", r.end); number("step", r.step);
        number("freqStartX", r.freqStartX); number("freqEndX", r.freqEndX);
        number("freqStartY", r.freqStartY); number("freqEndY", r.freqEndY);
        if (p.mode == CalibMode::Calib_Temp_Tower) {
            for (const char* key : {"start", "end"}) {
                option_key = key;
                unsigned long n = 0;
                const auto& text = field(p, key).value;
                if (text.find('-') != std::string::npos || !parse_number(text, n))
                    throw std::invalid_argument("Temperature input must be unsigned integers");
            }
        }
        const auto& print = field(p, "print_numbers").value;
        option_key = "print_numbers";
        if (print != "0" && print != "1") throw std::invalid_argument("Invalid print numbers flag");
        r.print_numbers = print == "1";
        r.test_model = choice(p, "test_model"); r.shaper_type = field(p, "shaper_type").value;
        const auto batch = [&](const char* key, std::vector<int>& out) {
            option_key = key;
            auto text = field(p, key).value;
            if (text.find_first_not_of("0123456789,") != std::string::npos)
                throw std::invalid_argument("Expected comma-separated positive integers: " + field(p, key).label);
            std::replace(text.begin(), text.end(), ',', ' ');
            std::istringstream in(text); in.imbue(std::locale::classic());
            // Original ParseStringValues: an int stream stops at an overflow,
            // retaining already parsed positive values rather than inventing
            // another rejection rule or sampling limit.
            std::copy_if(std::istream_iterator<int>(in), std::istream_iterator<int>(), std::back_inserter(out),
                         [](int n) { return n > 0; });
        };
        batch("accelerations", r.accelerations); batch("speeds", r.speeds);
        const int flow = choice(p, "flow_type");
        r.flow_linear = flow >= 2; r.flow_pass = flow % 2 + 1;
        r.flow_pattern = choice(p, "flow_pattern") == 1 ? CalibrationRequest::FlowPattern::Monotonic : CalibrationRequest::FlowPattern::ArchimedeanChords;
        if (p.mode == CalibMode::Calib_Flow_Rate) {
            option_key = "flow_filament_slot";
            const int slot = choice(p, "flow_filament_slot");
            if (slot < 0) throw std::invalid_argument("Choose a valid flow material slot");
            r.flow_filament_slot = std::size_t(slot);
        }
        const auto config = parameter_config(p.config);
        if (is_pa(p.mode)) {
            option_key = "pa_filament_slot";
            const int slot = choice(p, "pa_filament_slot");
            if (slot < 0) throw std::invalid_argument("Choose a valid PA calibration material");
            r.pa_target = orca::resolve_pa_target(config, std::size_t(slot));
        }
        option_key.clear();
        // Keep all mode-specific bounds and firmware rules in the existing
        // source adapter used by Library::prepare_calibration.
        const auto native = orca::dialog_parameters(r, config);
        r.freqStartY = native.freqStartY; r.freqEndY = native.freqEndY; r.shaper_type = native.shaper_type;
        result.diagnostics = orca::calibration_warnings(r, config);
        result.success = true;
    } catch (const std::exception& e) {
        result.diagnostics.push_back({"calibration", e.what(), false, option_key});
    }
    return result;
}

CalibrationFlowResult CalibrationTask::flow_result(std::size_t plate_index, std::size_t object_index) const
{
    CalibrationFlowResult result;
    try {
        if (!impl_->flow_target || plate_index >= impl_->plates.size() ||
            object_index >= impl_->plates[plate_index].objects.size())
            throw std::invalid_argument("Flow sample is outside this calibration task");
        const auto& sample = impl_->plates[plate_index].objects[object_index].flow_sample;
        if (!sample || !std::isfinite(sample->calibrated_flow_ratio) || sample->calibrated_flow_ratio <= 0)
            throw std::invalid_argument("Flow sample has no positive finite calibrated ratio");
        auto native = parameter_config(impl_->request.config);
        auto* ratios = native.option<Slic3r::ConfigOptionFloats>("filament_flow_ratio");
        const auto& target = *impl_->flow_target;
        // Expand a broadcast without changing the effective value of other slots.
        while (ratios->values.size() < native.option<Slic3r::ConfigOptionFloats>("filament_diameter")->values.size())
            ratios->values.push_back(ratios->values.front());
        ratios->values.at(target.slot) = sample->calibrated_flow_ratio;
        result.config_patch.emplace_back("filament_flow_ratio", ratios->serialize());
        auto checked = Config::for_overrides(impl_->request.config, ConfigScope::Full);
        const auto applied = checked.apply_patch(result.config_patch);
        const auto validation = applied ? checked.validate() : applied.diagnostics;
        if (!applied || !validation.empty()) {
            for (const auto& d : validation) result.diagnostics.push_back({"flow_result", d.message, false, d.key});
            result.config_patch.clear();
            return result;
        }
        result.logical_extruder_index = target.logical_extruder;
        result.physical_tool_index = target.physical_tool;
        result.nozzle_diameter_mm = target.nozzle_diameter;
        result.success = true;
    } catch (const std::exception& e) {
        result.config_patch.clear();
        result.diagnostics.push_back({"flow_result", e.what(), false});
    }
    return result;
}
} // namespace libslicer
