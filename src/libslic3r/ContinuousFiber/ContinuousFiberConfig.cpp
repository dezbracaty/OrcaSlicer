#include "ContinuousFiberConfig.hpp"
#include "PreparedFiberPath.hpp"

#include "../Layer.hpp"
#include "../Print.hpp"
#include "../Geometry.hpp"

#include <algorithm>
#include <cmath>
#include <locale>
#include <stdexcept>
#include <sstream>
#include <set>

namespace Slic3r {

const std::array<std::string_view, 45>& fiber_mask_parameter_keys()
{
    static constexpr std::array<std::string_view, 45> keys{{
        "generate_reinforced_perimeters",
        "fiber_contour_include_holes",
        "fiber_contour_allow_partial_holes",
        "fiber_connect_adjacent_rings",
        "fiber_connection_tail_trim_widths",
        "fiber_connection_head_trim_widths",
        "outer_reinforced_perimeters_counts",
        "reinforced_perimeters_filament",
        "fiber_contour_boundary_clearance",
        "fiber_contour_bend_radius",
        "generate_reinforced_infills",
        "reinforced_infill_pattern",
        "reinforced_infill_density",
        "reinforced_infill_filament",
        "fiber_infill_angle_sequence",
        "fiber_infill_bend_radius",
        "fiber_corner_stabilization_length",
        "fiber_concentric_corner_stabilization_length",
        "fiber_width",
        "fiber_contour_layer_interval",
        "fiber_infill_layer_interval",
        "fiber_minimum_path_length",
        "fiber_minimum_effective_length",
        "fiber_contour_infill_clearance",
        "fiber_resin_overlap",
        "fiber_contour_max_speed",
        "fiber_infill_max_speed",
        "fiber_contour_min_speed",
        "fiber_infill_min_speed",
        "fiber_contour_feed_ratio",
        "fiber_infill_feed_ratio",
        "fiber_infill_turn_feed_multiplier",
        "fiber_contour_acceleration",
        "fiber_infill_acceleration",
        "fiber_resin_fill_pattern",
        "fiber_resin_fill_density",
        "fiber_resin_fill_direction",
        "fiber_resin_fill_rotate_template",
        "fiber_resin_fill_align_to_model",
        "fiber_resin_fill_line_width",
        "fiber_resin_fill_multiline",
        "fiber_resin_fill_anchor",
        "fiber_resin_fill_anchor_max",
        "fiber_resin_fill_speed",
        "fiber_resin_fill_acceleration",
    }};
    return keys;
}

bool is_fiber_mask_parameter(std::string_view key)
{
    const auto& keys = fiber_mask_parameter_keys();
    return std::find(keys.begin(), keys.end(), key) != keys.end();
}


bool is_fiber_execution_parameter(std::string_view key)
{
    static const std::set<std::string_view> keys={"filament_map","filament_map_mode","physical_extruder_map",
        "filament_process_type","filament_exclude_from_wipe_tower","filament_slots_bound_to_physical_tools","toolhead_process_capabilities","toolhead_filament_capacity","filament_printable",
        "extruder_offset","z_offset","nozzle_diameter","printable_area","bed_exclude_area","printable_height",
        "extruder_printable_area","extruder_printable_height","gcode_flavor","single_extruder_multi_material",
        "use_relative_e_distances","use_volumetric_e","enable_arc_fitting","spiral_mode",
        "enable_pressure_advance","pressure_advance","fiber_cut_gcode"};
    return keys.count(key) || key.substr(0,15)=="toolhead_fiber_" || key.substr(0,18)=="machine_max_speed_" ||
        key.substr(0,25)=="machine_max_acceleration_";
}

FiberMachineProtocol fiber_machine_protocol(const GCodeConfig& config)
{
    if (std::find(config.toolhead_fiber_protocol_id.values.begin(),
                  config.toolhead_fiber_protocol_id.values.end(), "p3-shared-e-v1") !=
        config.toolhead_fiber_protocol_id.values.end())
        return FiberMachineProtocol::P3SharedE;
    return std::find(config.toolhead_fiber_protocol_id.values.begin(),
                     config.toolhead_fiber_protocol_id.values.end(), "cfsys-v1") !=
                     config.toolhead_fiber_protocol_id.values.end() ?
        FiberMachineProtocol::Cfsys : FiberMachineProtocol::LinearE;
}

bool is_fiber_filament(const GCodeConfig& config, unsigned filament)
{
    return filament < config.filament_process_type.values.size() &&
           config.filament_process_type.values[filament] == "continuous_fiber";
}

bool has_fiber_tool(const GCodeConfig& config)
{
    const auto& capabilities = config.toolhead_process_capabilities.values;
    return std::any_of(capabilities.begin(), capabilities.end(), [](const auto& capability) {
        return capability == "continuous_fiber" || capability == "thermoplastic+continuous_fiber";
    });
}

bool tool_accepts_process(const GCodeConfig& config, unsigned physical, const std::string& process)
{
    if (physical >= config.physical_extruder_map.size()) return false;
    // Older thermoplastic profiles have a single default capability entry.
    const auto& capabilities = config.toolhead_process_capabilities.values;
    const std::string capability = physical < capabilities.size() ? capabilities[physical] :
        (has_fiber_tool(config) ? "" : "thermoplastic");
    return (process == "thermoplastic" || process == "continuous_fiber") &&
        (capability == process || capability == "thermoplastic+continuous_fiber");
}

// Material selection needs a valid owner, independently of whether that
// machine's fiber execution protocol has been configured yet.
static ResolvedFiberTool resolve_fiber_tool_binding(const GCodeConfig& config, unsigned filament)
{
    if (!is_fiber_filament(config, filament))
        throw std::invalid_argument("Fiber path requires an explicitly declared continuous_fiber material");
    if (filament >= config.filament_map.values.size())
        throw std::invalid_argument("Missing fiber filament mapping");
    const int logical = config.filament_map.values[filament]-1;
    if (logical < 0 || size_t(logical) >= config.physical_extruder_map.values.size())
        throw std::invalid_argument("Missing fiber physical extruder mapping");
    const int physical = config.physical_extruder_map.values[logical];
    if (std::count(config.physical_extruder_map.values.begin(), config.physical_extruder_map.values.end(), physical) != 1)
        throw std::invalid_argument("Fiber physical tool mapping is ambiguous");
    if (physical < 0 || !tool_accepts_process(config, unsigned(physical), "continuous_fiber"))
        throw std::invalid_argument("Fiber material is not mapped to a fiber-capable physical tool");
    if (config.filament_slots_bound_to_physical_tools.value && filament != unsigned(physical))
        throw std::invalid_argument("Fiber mapping conflicts with physical slot binding");
    return {filament, unsigned(logical), unsigned(physical), 0};
}

void validate_material_tool_bindings(const GCodeConfig& config)
{
    const bool cfsys = std::find(config.toolhead_fiber_protocol_id.values.begin(),
        config.toolhead_fiber_protocol_id.values.end(), "cfsys-v1") != config.toolhead_fiber_protocol_id.values.end();
    // Other machines may still have provisional auto-mapping and broadcast
    // material vectors here; their final fiber paths use resolve_fiber_tool.
    if (!cfsys && config.toolhead_filament_capacity.values.empty()) return;
    if (!has_fiber_tool(config) && !cfsys &&
        std::find(config.filament_process_type.values.begin(), config.filament_process_type.values.end(),
                  "continuous_fiber") == config.filament_process_type.values.end()) return;
    if (cfsys && (config.physical_extruder_map.size() != 2 ||
        std::count(config.physical_extruder_map.values.begin(), config.physical_extruder_map.values.end(), 0) != 1 ||
        std::count(config.physical_extruder_map.values.begin(), config.physical_extruder_map.values.end(), 1) != 1 ||
        !tool_accepts_process(config, 0, "thermoplastic") ||
        tool_accepts_process(config, 0, "continuous_fiber") ||
        !tool_accepts_process(config, 1, "continuous_fiber") ||
        config.toolhead_fiber_protocol_id.values != std::vector<std::string>{"", "cfsys-v1"}))
        throw std::invalid_argument("CFSYS requires thermoplastic T0 and continuous-fiber T1");
    if (config.filament_map.size() != config.filament_diameter.size() ||
        config.filament_process_type.size() != config.filament_diameter.size())
        throw std::invalid_argument("Every material must have a process type and tool mapping");
    std::vector<size_t> counts(config.physical_extruder_map.size(), 0);
    const auto& capacities = config.toolhead_filament_capacity.values;
    if (!capacities.empty() && capacities.size() != counts.size())
        throw std::invalid_argument("Material capacities must match the physical tool count");
    for (size_t filament = 0; filament < config.filament_map.size(); ++filament) {
        const int logical = config.filament_map.values[filament] - 1;
        if (logical < 0 || size_t(logical) >= config.physical_extruder_map.size())
            throw std::invalid_argument("Invalid tool mapping for material " + std::to_string(filament));
        const int physical = config.physical_extruder_map.values[logical];
        if (physical < 0 || !tool_accepts_process(config, unsigned(physical), config.filament_process_type.values[filament]))
            throw std::invalid_argument("Material " + std::to_string(filament) + " is incompatible with physical tool " + std::to_string(physical));
        if (is_fiber_filament(config, unsigned(filament))) {
            if (!cfsys && config.toolhead_process_capabilities.values[physical] == "thermoplastic+continuous_fiber")
                resolve_fiber_tool_binding(config, unsigned(filament));
            else
                resolve_fiber_tool(config, unsigned(filament));
        }
        if (!capacities.empty() && (capacities[physical] < 1 || ++counts[physical] > size_t(capacities[physical])))
            throw std::invalid_argument("Material capacity exceeded for physical tool " + std::to_string(physical));
    }
    if (!capacities.empty() && std::find(counts.begin(), counts.end(), 0) != counts.end())
        throw std::invalid_argument("Each configured physical tool requires an initial material slot");
}

ResolvedFiberTool resolve_fiber_tool(const GCodeConfig& config, unsigned filament)
{
    auto tool = resolve_fiber_tool_binding(config, filament);
    const unsigned physical = tool.physical_tool_id;
    if (size_t(physical) >= config.toolhead_fiber_e_units_per_mm.values.size() ||
        size_t(physical) >= config.toolhead_fiber_protocol_id.values.size())
        throw std::invalid_argument("Missing physical fiber tool protocol or E units");
    auto protocol = config.toolhead_fiber_protocol_id.values[physical];
    // Older P3 projects declare the shared hardware protocol only on T5.
    if (protocol.empty() && fiber_machine_protocol(config) == FiberMachineProtocol::P3SharedE)
        protocol = "p3-shared-e-v1";
    if (protocol.empty())
        throw std::invalid_argument("Missing continuous-fiber protocol for physical tool " + std::to_string(physical));
    if (protocol != "linear-e-v1" && protocol != "cfsys-v1" && protocol != "p3-shared-e-v1")
        throw std::invalid_argument("Unsupported fiber machine protocol");
    const double units = config.toolhead_fiber_e_units_per_mm.values[physical];
    if (!std::isfinite(units) || units <= 0)
        throw std::invalid_argument("Invalid physical fiber E units/mm");
    // The device contract fixes physical T1, not the material's list position.
    if (protocol == "cfsys-v1") {
        if (config.gcode_flavor != gcfKlipper || units != 1.0 || physical != 1)
            throw std::invalid_argument("CFSYS requires physical fiber T1 with linear millimeter E");
        tool.protocol = FiberMachineProtocol::Cfsys;
    }
    if (protocol == "p3-shared-e-v1") {
        tool.protocol = FiberMachineProtocol::P3SharedE;
        // Sharing E/heater state does not make P3's six nozzle docks a
        // single-nozzle MMU. That flag also enables MMU unloading/loading.
        if (config.gcode_flavor != gcfKlipper || config.single_extruder_multi_material.value ||
            !config.filament_slots_bound_to_physical_tools.value ||
            config.physical_extruder_map.values != std::vector<int>{0,1,2,3,4,5} ||
            units != 1.0 || !config.use_relative_e_distances.value)
            throw std::invalid_argument("P3 fiber requires multi-nozzle shared-channel Klipper, six bound docks and relative linear millimeter E");
        if (std::find(config.toolhead_fiber_protocol_id.values.begin(),
                      config.toolhead_fiber_protocol_id.values.end(), "cfsys-v1") !=
            config.toolhead_fiber_protocol_id.values.end())
            throw std::invalid_argument("P3 and CFSYS fiber execution protocols cannot be combined");
    }
    tool.e_units_per_mm = units;
    return tool;
}

void require_fiber_safe_script(const std::string& script, const char* name,
    FiberMachineProtocol protocol, bool expanded)
{
    const std::string scope(name);
    const bool startup = scope == "machine_start_gcode";
    const bool shutdown = scope == "machine_end_gcode";
    // Explicit command list from the old CFSYS CF1/Alpha500 machine profiles.
    // Opaque firmware setup/teardown is confined to machine boundaries, not
    // smuggled into a deposited Fiber span or a material-change script.
    static const std::set<std::string> startup_macros {
        "CF1004", "CF1005", "CF1006", "CF1008", "CF1009", "CF1010", "CF1011", "CF1012",
        "CF1013", "CF1015", "CF1016", "CF1018", "CF1019",
        "DF1004", "DF1005", "DF1006", "DF1008", "DF1009", "DF1010", "DF1011", "DF1012",
        "DF1013", "DF1015", "DF1016", "DF1018", "DF1019",
        "CLEAR_PAUSE", "Wipe_the_nozzle", "PRINT_START", "t_z_offset_calibrate", "SET_HEATER_TEMPERATURE"
    };
    static const std::set<std::string> setup_commands {
        "G28", "M104", "M109", "M140", "M190", "M141", "M191", "M106", "M107", "M400", "G4"
    };
    std::istringstream input(script);
    std::string line;
    while (std::getline(input, line)) {
        const auto comment = line.find(';');
        if (comment != std::string::npos &&
            (line.substr(comment + 1).find("FIBER_") == 0 || line.substr(comment + 1).find("TOOL_BINDING ") == 0))
            throw std::invalid_argument("Custom scripts cannot inject Fiber process metadata");
        line = line.substr(0, comment);
        std::istringstream words(line);
        std::string command;
        if (!(words >> command)) continue;
        bool allowed = false;
        if (protocol == FiberMachineProtocol::P3SharedE) {
            const bool change = scope == "change_filament_gcode";
            const bool before = scope == "before_layer_change_gcode";
            // The P3 adapter reuses the existing dock-change template at a
            // process boundary. Expanded commands are checked again before
            // they reach the writer; no arbitrary macros or Fiber metadata.
            if (!expanded && (change || before) &&
                (line == "{if toolchange_z > 0}" || line == "{if layer_num == 0}" ||
                 (change && line == "{if filament_process_type[next_extruder] != \"continuous_fiber\" and new_retract_length_toolchange > 0}") ||
                 line == "{endif}" || (change && line == "{e_retracted[next_extruder] = 0}")))
                continue;
            if (!expanded && ((startup && command == "T[initial_tool]") ||
                              (change && command == "T{next_extruder}"))) {
                std::string extra;
                if (!(words >> extra)) continue;
            }
            const bool tool = command.size() == 2 && command[0] == 'T' && command[1] >= '0' && command[1] <= '5';
            if ((startup || change) && (tool || command == "G90" || command == "M83" || command == "M400")) {
                std::string extra;
                allowed = !(words >> extra);
            } else if ((startup && command == "G28") ||
                       ((startup || change || before) && command == "M109") ||
                       (change && command == "G1") ||
                       ((startup || change) && command == "G92") ||
                       (shutdown && (command == "M400" || command == "TURN_OFF_HEATERS" || command == "M107"))) {
                if (!expanded && (command == "G1" || command == "M109")) {
                    allowed = true;
                } else {
                    const std::string axes = command == "G28" ? "XYZ" : command == "M109" ? "S" :
                        command == "G1" ? "XYZEF" : command == "G92" ? "E" : "";
                    allowed = true;
                    bool argument = false;
                    char axis; double value;
                    while (words >> axis) {
                        argument = true;
                        if (axes.find(axis) == std::string::npos || !(words >> value) || !std::isfinite(value) ||
                            (command == "G92" && value != 0) ||
                            (command == "M109" && value <= 0) || (axis == 'F' && value <= 0)) {
                            allowed = false;
                            break;
                        }
                    }
                    if ((command == "G1" || command == "G92" || command == "M109") && !argument)
                        allowed = false;
                }
            } else if (scope == "machine_pause_gcode" && (command == "PAUSE" || command == "M601")) {
                std::string extra;
                allowed = !(words >> extra);
            }
            if (!allowed)
                throw std::invalid_argument(std::string("Unsupported P3 Fiber machine script command in ") + name + ": " + line);
            continue;
        }
        if (protocol == FiberMachineProtocol::Cfsys) {
            allowed = (startup && startup_macros.count(command)) ||
                (shutdown && command == "PRINT_END") ||
                ((startup || shutdown) && setup_commands.count(command)) ||
                (shutdown && command == "M84") ||
                (scope == "machine_pause_gcode" && (command == "PAUSE" || command == "M601"));
            if (startup && (command == "T0" || command == "T1" || command == "G90" || command == "M82" || command == "M83")) {
                std::string extra;
                allowed = !(words >> extra);
            }
            if (scope == "before_layer_change_gcode" && command == "G92") {
                char axis = 0; double position = 1; std::string extra;
                allowed = bool(words >> axis >> position) && axis == 'E' && position == 0 && !(words >> extra);
            }
            if (allowed && expanded && setup_commands.count(command)) {
                // Standard commands must have numeric, command-specific arguments.
                const std::string axes = command == "G28" ? "XYZ" : command == "G4" ? "PS" :
                    (command == "M104" || command == "M109") ? "STR" :
                    command == "M106" ? "PS" : (command == "M400" || command == "M107") ? "" : "SR";
                char axis; double value;
                while (words >> axis) {
                    if (axes.find(axis) == std::string::npos || !(words >> value) || !std::isfinite(value)) {
                        allowed = false;
                        break;
                    }
                }
            }
        }
        if (!allowed)
            throw std::invalid_argument(std::string("Unsupported Fiber machine script command in ") + name + ": " + command);
    }
}

void validate_fiber_cut_event(const std::string& script, FiberMachineProtocol protocol)
{
    if (protocol == FiberMachineProtocol::Cfsys || protocol == FiberMachineProtocol::P3SharedE) {
        std::vector<std::string> commands;
        std::istringstream input(script);
        std::string line;
        while (std::getline(input, line)) {
            line = line.substr(0, line.find(';'));
            std::istringstream words(line);
            std::string command, extra;
            if (!(words >> command)) continue;
            if (words >> extra) throw std::invalid_argument("Unexpected fiber cut argument");
            commands.push_back(command);
        }
        if (commands != std::vector<std::string>{"M400", "S0", "M400"})
            throw std::invalid_argument("Fiber cut event must be M400 / S0 / M400");
        return;
    }
    // A deliberately small standard-command protocol, not a macro whitelist.
    // No templates, modal changes, tool selection, axis movement or hidden macros.
    bool actuator = false, waited = false;
    std::istringstream input(script);
    std::string line;
    while (std::getline(input, line)) {
        line = line.substr(0, line.find(';'));
        std::istringstream words(line);
        std::string command;
        if (!(words >> command)) continue;
        if (command != "M400" && command != "M42" && command != "G4")
            throw std::invalid_argument("Unverified fiber cut command: " + command);
        char key; double value; bool pin = false, state = false, duration = false;
        while (words >> key) {
            if (!(words >> value) || !std::isfinite(value) || value < 0)
                throw std::invalid_argument("Invalid fiber cut parameter");
            if (command == "M42" && key == 'P') pin = true;
            else if (command == "M42" && key == 'S' && value <= 255) state = true;
            else if (command == "G4" && (key == 'P' || key == 'S') && value > 0) duration = true;
            else throw std::invalid_argument("Unsupported fiber cut parameter");
        }
        if (command == "M42") {
            if (!pin || !state) throw std::invalid_argument("Fiber cut needs an explicit pin and state");
            actuator = true; waited = false;
        }
        if (command == "G4") {
            if (!duration) throw std::invalid_argument("Fiber cut needs a positive settling time");
            if (actuator) waited = true;
        }
    }
    if (!actuator || !waited)
        throw std::invalid_argument("Fiber cut requires an explicit actuator and subsequent settling wait");
}

bool continuous_fiber_enabled(const PrintRegionConfig& config)
{
    return config.generate_reinforced_perimeters.value || config.generate_reinforced_infills.value;
}

bool continuous_fiber_active_on_layer(const PrintRegionConfig& config, size_t layer_id)
{
    ContinuousFiberConfig schedule;
    schedule.contour_enabled = config.generate_reinforced_perimeters.value;
    schedule.infill_enabled = config.generate_reinforced_infills.value;
    schedule.contour_layer_interval = config.fiber_contour_layer_interval.value;
    schedule.infill_layer_interval = config.fiber_infill_layer_interval.value;
    return schedule.active_on_layer(layer_id);
}

namespace {
bool fiber_role_active(bool enabled, int interval, size_t layer_id)
{
    if (interval < 1) throw std::invalid_argument("Fiber layer intervals must be positive integers");
    return enabled && layer_id % size_t(interval) == 0;
}
}

bool ContinuousFiberConfig::contour_active_on_layer(size_t layer_id) const
{
    return fiber_role_active(contour_enabled, contour_layer_interval, layer_id);
}

bool ContinuousFiberConfig::infill_active_on_layer(size_t layer_id) const
{
    return fiber_role_active(infill_enabled, infill_layer_interval, layer_id);
}

bool ContinuousFiberConfig::active_on_layer(size_t layer_id) const
{
    const bool contour = contour_active_on_layer(layer_id);
    const bool infill = infill_active_on_layer(layer_id);
    return contour || infill;
}

std::vector<double> parse_fiber_infill_angle_sequence(std::string_view serialized)
{
    const auto trim=[](std::string_view value) {
        const size_t first=value.find_first_not_of(" \t\r\n");
        if (first==std::string_view::npos) return std::string_view{};
        return value.substr(first,value.find_last_not_of(" \t\r\n")-first+1);
    };
    serialized=trim(serialized);
    std::vector<double> angles;
    if (serialized.empty())
        throw std::invalid_argument("fiber_infill_angle_sequence must contain comma-separated angles in [0,360)");
    size_t first=0;
    while (first<=serialized.size()) {
        const size_t separator=serialized.find(',',first);
        const std::string_view token=trim(serialized.substr(first,separator==std::string_view::npos?
            separator:separator-first));
        double degrees=0;
        std::istringstream input{std::string(token)};
        input.imbue(std::locale::classic());
        if (token.empty() || !(input>>degrees) || !(input>>std::ws).eof() ||
            !std::isfinite(degrees) || degrees<0 || degrees>=360)
            throw std::invalid_argument("fiber_infill_angle_sequence must contain comma-separated angles in [0,360)");
        angles.push_back(degrees);
        if (separator==std::string_view::npos) break;
        first=separator+1;
    }
    return angles;
}

std::optional<double> fiber_infill_angle_for_layer(std::string_view serialized,
    size_t layer_id, size_t layer_interval)
{
    if (layer_interval==0)
        throw std::invalid_argument("fiber_infill_layer_interval must be positive");
    const auto angles=parse_fiber_infill_angle_sequence(serialized);
    const size_t fiber_layer=layer_id/layer_interval;
    return Geometry::deg2rad(std::fmod(angles[fiber_layer%angles.size()],180.0));
}

Flow resin_infill_flow(const LayerRegion& region, double height, bool first_layer)
{
    const PrintObject& object = *region.layer()->object();
    const auto& print_config = object.print()->config();
    auto width = first_layer && print_config.initial_layer_line_width.value > 0 ?
        print_config.initial_layer_line_width : region.region().config().fiber_resin_fill_line_width;
    if (width.value == 0) width = object.config().line_width;
    const double nozzle = print_config.nozzle_diameter.get_at(region.region().extruder(frInfill) - 1);
    return Flow::new_from_config_width(frInfill, width, nozzle, height);
}

PrintRegionConfig resolve_resin_fill_config(const PrintRegionConfig& config)
{
    PrintRegionConfig result = config;
    switch (config.fiber_resin_fill_pattern.value) {
    case ipRectilinear: case ipGrid: case ipTriangles: case ipCubic: case ipGyroid: case ipConcentric: break;
    default: throw std::invalid_argument("Unsupported independent resin infill pattern");
    }
    const auto check = [](double v, const char* key, double lo, double hi) {
        if (!std::isfinite(v) || v < lo || v > hi)
            throw std::invalid_argument(std::string("Invalid ") + key);
    };
    check(config.fiber_resin_fill_density.value, "fiber_resin_fill_density", 0, 100);
    check(config.fiber_resin_fill_direction.value, "fiber_resin_fill_direction", 0, 360);
    check(config.fiber_resin_fill_line_width.value, "fiber_resin_fill_line_width", 0, 1000);
    check(config.fiber_resin_fill_multiline.value, "fiber_resin_fill_multiline", 1, 100);
    check(config.fiber_resin_fill_anchor.value, "fiber_resin_fill_anchor", 0, HUGE_VAL);
    check(config.fiber_resin_fill_anchor_max.value, "fiber_resin_fill_anchor_max", 0, HUGE_VAL);
    check(config.fiber_resin_fill_speed.value, "fiber_resin_fill_speed", 1, HUGE_VAL);
    check(config.fiber_resin_fill_acceleration.value, "fiber_resin_fill_acceleration", 0, HUGE_VAL);
    result.sparse_infill_density = config.fiber_resin_fill_density;
    result.sparse_infill_pattern = config.fiber_resin_fill_pattern;
    result.infill_direction = config.fiber_resin_fill_direction;
    result.sparse_infill_rotate_template = config.fiber_resin_fill_rotate_template;
    result.align_infill_direction_to_model = config.fiber_resin_fill_align_to_model;
    result.sparse_infill_line_width = config.fiber_resin_fill_line_width;
    result.fill_multiline = config.fiber_resin_fill_multiline;
    result.infill_anchor = config.fiber_resin_fill_anchor;
    result.infill_anchor_max = config.fiber_resin_fill_anchor_max;
    auto& resin_speeds = result.sparse_infill_speed.values;
    resin_speeds.assign(std::max(size_t(1), resin_speeds.size()), config.fiber_resin_fill_speed.value);
    return result;
}

void validate_fiber_process_config(const ContinuousFiberConfig& config, FiberPathPurpose purpose, FiberFinishStrategy finish_strategy)
{
    const auto check = [](double value, const char* name, bool positive = false) {
        if (!std::isfinite(value) || (positive ? value <= 0 : value < 0))
            throw std::invalid_argument(std::string(name) + (positive ? " must be finite and positive" : " must be finite and non-negative"));
    };
    const std::pair<const char*, double> common[] = {
        {"fiber_minimum_path_length", config.minimum_path_length_mm},
        {"fiber_minimum_effective_length", config.minimum_effective_length_mm},
        {"fiber_cut_to_contact_length", config.cut_to_contact_length_mm},
        {"fiber_prefeed_extra_length", config.prefeed_extra_length_mm},
        {"fiber_prefeed_speed", config.prefeed_speed_mm_s},
        {"fiber_z_hop_height", config.z_hop_height_mm},
        {"fiber_landing_length", config.landing_length_mm},
        {"fiber_landing_speed", config.landing_speed_mm_s},
        {"fiber_start_speed", config.start_speed_mm_s},
        {"fiber_start_stabilization_length", config.start_stabilization_length_mm},
        {"fiber_outside_tolerance", config.outside_tolerance_mm2},
        {"fiber_resin_overlap", config.resin_overlap_mm}
    };
    for (const auto& [name, value] : common) check(value, name);
    check(config.corner_transition_length_mm, "fiber_corner_transition_length", true);
    check(config.speed_sampling_length_mm, "fiber_speed_sampling_length", true);
    if (config.contour_layer_interval <= 0 || config.infill_layer_interval <= 0 || config.adhesion_dwell_ms < 0)
        throw std::invalid_argument("Invalid continuous fiber layer interval or adhesion dwell");
    if (config.cut_to_contact_length_mm + config.prefeed_extra_length_mm > 0)
        check(config.prefeed_speed_mm_s, "fiber_prefeed_speed", true);
    if (config.z_hop_height_mm > 0)
        check(config.landing_speed_mm_s, "fiber_landing_speed", true);
    if (config.start_stabilization_length_mm > 0 || config.z_hop_height_mm == 0)
        check(config.start_speed_mm_s, "fiber_start_speed", true);
    if (config.cut_to_contact_length_mm > 0) {
        check(config.tail_min_speed_mm_s, "fiber_tail_min_speed", true);
        check(config.tail_max_speed_mm_s, "fiber_tail_max_speed", true);
        check(config.tail_speed_step_length_mm, "fiber_tail_speed_step_length", true);
        if (config.tail_min_speed_mm_s > config.tail_max_speed_mm_s)
            throw std::invalid_argument("Continuous fiber tail minimum speed exceeds maximum speed");
    }
    const bool contour = purpose == FiberPathPurpose::Contour;
    const double minimum = contour ? config.contour_min_speed_mm_s : config.infill_min_speed_mm_s;
    const double maximum = contour ? config.contour_max_speed_mm_s : config.infill_max_speed_mm_s;
    check(minimum, contour ? "fiber_contour_min_speed" : "fiber_infill_min_speed", true);
    check(maximum, contour ? "fiber_contour_max_speed" : "fiber_infill_max_speed", true);
    if (minimum > maximum) throw std::invalid_argument("Continuous fiber minimum speed exceeds maximum speed");
    check(contour ? config.contour_feed_ratio : config.infill_feed_ratio, "fiber feed ratio", true);
    if (!contour)
        check(config.infill_turn_feed_multiplier, "fiber_infill_turn_feed_multiplier", true);
    check(contour ? config.contour_feed_correction : config.infill_feed_correction, "fiber feed correction", true);
    check(contour ? config.contour_acceleration_mm_s2 : config.infill_acceleration_mm_s2, "fiber acceleration", true);
    if (is_rectilinear_fiber_infill(config, purpose) && finish_strategy != FiberFinishStrategy::TangentExtension)
        throw std::invalid_argument("Rectilinear fiber infill requires a tangent finish strategy");
    if (finish_strategy != FiberFinishStrategy::LoopOverlap && finish_strategy != FiberFinishStrategy::TangentExtension)
        throw std::invalid_argument("Fiber finish requires an explicit loop or tangent strategy");
    const bool loop_finish = finish_strategy == FiberFinishStrategy::LoopOverlap;
    const double finish = loop_finish ? config.finish_overlap_length_mm : config.finish_extension_length_mm;
    check(finish, loop_finish ? "fiber_finish_overlap_length" : "fiber_finish_extension_length");
    if (finish > 0) check(config.finish_motion_speed_mm_s, "fiber_finish_motion_speed", true);
    if (config.connect_adjacent_rings) {
        check(config.connection_tail_trim_widths, "fiber_connection_tail_trim_widths");
        check(config.connection_head_trim_widths, "fiber_connection_head_trim_widths");
    }
    if (contour) {
        check(config.contour_boundary_clearance_mm, "fiber_contour_boundary_clearance");
        check(config.contour_bend_radius_mm, "fiber_contour_bend_radius");
        if (config.contour_count < 0) throw std::invalid_argument("Invalid fiber contour count");
    }
    if (contour && config.concentric_infill())
        check(config.concentric_corner_stabilization_length_mm, "fiber_concentric_corner_stabilization_length");
    if (!contour) {
        check(config.infill_bend_radius_mm, "fiber_infill_bend_radius");
        check(config.corner_stabilization_length_mm, "fiber_corner_stabilization_length");
    }
    if (config.contour_enabled && config.infill_enabled)
        check(config.contour_infill_clearance_mm, "fiber_contour_infill_clearance");
}

bool fiber_concentric_uses_contour_process(const PrintRegionConfig& config)
{
    return config.generate_reinforced_infills.value && config.reinforced_infill_pattern.value==ipConcentric;
}

ContinuousFiberConfig fiber_ring_reference_config(const ContinuousFiberConfig& config)
{
    ContinuousFiberConfig result=config;
    const ContinuousFiberConfig defaults;
    result.contour_enabled=true;
    if (config.concentric_infill()) result.contour_count=fiber_contour_depth_limit;
    result.infill_enabled=false;
    result.infill_pattern=defaults.infill_pattern;
    result.infill_density=0;
    result.rectilinear_angle_radians.reset();
    result.infill_flow=defaults.infill_flow;
    result.infill_material=defaults.infill_material;
    result.infill_min_speed_mm_s=defaults.infill_min_speed_mm_s;
    result.infill_max_speed_mm_s=defaults.infill_max_speed_mm_s;
    result.infill_acceleration_mm_s2=defaults.infill_acceleration_mm_s2;
    result.infill_feed_ratio=defaults.infill_feed_ratio;
    result.infill_turn_feed_multiplier=defaults.infill_turn_feed_multiplier;
    result.infill_feed_correction=defaults.infill_feed_correction;
    result.infill_bend_radius_mm=defaults.infill_bend_radius_mm;
    result.corner_stabilization_length_mm=defaults.corner_stabilization_length_mm;
    result.concentric_corner_stabilization_length_mm=config.concentric_infill()?
        config.concentric_corner_stabilization_length_mm:defaults.concentric_corner_stabilization_length_mm;
    result.contour_infill_clearance_mm=0;
    // finish_extension remains active: an open hole uses it even for Contour.
    return result;
}

static ContinuousFiberConfig resolve_region_fiber_config(
    const PrintConfig& print_config, const PrintRegionConfig& source, double layer_height, size_t layer_id)
{
    ContinuousFiberConfig result;
    result.contour_enabled = source.generate_reinforced_perimeters.value;
    result.infill_enabled = source.generate_reinforced_infills.value;
    result.contour_layer_interval = source.fiber_contour_layer_interval.value;
    result.infill_layer_interval = source.fiber_infill_layer_interval.value;
    if (result.contour_layer_interval < 1 || result.infill_layer_interval < 1)
        throw std::invalid_argument("Fiber layer intervals must be positive integers");
    const bool contour_scheduled = result.contour_active_on_layer(layer_id);
    result.infill_enabled = result.infill_active_on_layer(layer_id);
    const bool concentric = result.infill_enabled && fiber_concentric_uses_contour_process(source);
    // Concentric infill still needs the configured contour band to locate its inner rings.
    if (!concentric)
        result.contour_enabled = contour_scheduled;
    result.minimum_path_length_mm = source.fiber_minimum_path_length.value;
    result.minimum_effective_length_mm = source.fiber_minimum_effective_length.value;
    result.resin_overlap_mm = source.fiber_resin_overlap.value;
    result.prefeed_extra_length_mm = source.fiber_prefeed_extra_length.value;
    result.prefeed_speed_mm_s = source.fiber_prefeed_speed.value;
    result.z_hop_height_mm = source.fiber_z_hop_height.value;
    result.landing_length_mm = source.fiber_landing_length.value;
    result.landing_speed_mm_s = source.fiber_landing_speed.value;
    result.adhesion_dwell_ms = std::max(0, source.fiber_adhesion_dwell_ms.value);
    result.start_speed_mm_s = source.fiber_start_speed.value;
    result.start_stabilization_length_mm = source.fiber_start_stabilization_length.value;
    result.outside_tolerance_mm2 = source.fiber_outside_tolerance.value;
    result.corner_transition_length_mm = source.fiber_corner_transition_length.value;
    result.speed_sampling_length_mm = source.fiber_speed_sampling_length.value;
    result.tail_min_speed_mm_s = source.fiber_tail_min_speed.value;
    result.tail_max_speed_mm_s = source.fiber_tail_max_speed.value;
    result.tail_speed_step_length_mm = source.fiber_tail_speed_step_length.value;
    result.finish_motion_speed_mm_s = source.fiber_finish_motion_speed.value;
    result.finish_extension_length_mm = source.fiber_finish_extension_length.value;
    if (contour_scheduled && result.infill_enabled && !concentric)
        result.contour_infill_clearance_mm = source.fiber_contour_infill_clearance.value;

    if (print_config.fiber_cut_gcode.value.find_first_not_of(" \t\r\n") == std::string::npos)
        throw std::runtime_error("Continuous fiber is enabled, but the selected machine has no fiber cut command");
    result.cut_to_contact_length_mm = print_config.fiber_cut_to_contact_length.value;
    const auto correction_for = [&](unsigned material) {
        if (material == 0 || material > print_config.filament_fiber_feed_correction.values.size())
            throw std::runtime_error("Missing fiber feed correction for material");
        return print_config.filament_fiber_feed_correction.values[material - 1];
    };
    const double width = source.fiber_width.value;
    if (!std::isfinite(width) || width <= 0 || result.resin_overlap_mm >= 0.5 * width)
        throw std::runtime_error("fiber_width must be positive and fiber_resin_overlap smaller than half its width");
    const auto flow_for = [&](unsigned material) {
        if (material == 0 || material > print_config.filament_map.values.size())
            throw std::runtime_error("Continuous fiber material has no extruder mapping");
        const int extruder = print_config.filament_map.values[material - 1] - 1;
        if (extruder < 0 || size_t(extruder) >= print_config.nozzle_diameter.values.size())
            throw std::runtime_error("Continuous fiber extruder is outside the configured nozzle set");
        const float nozzle = float(print_config.nozzle_diameter.values[extruder]);
        // Width is explicit and shared by both path roles. No nozzle-based auto width.
        return Flow(float(width), float(layer_height), nozzle);
    };
    if (result.contour_enabled || concentric) {
        result.connect_adjacent_rings = source.fiber_connect_adjacent_rings.value;
        result.connection_tail_trim_widths = source.fiber_connection_tail_trim_widths.value;
        result.connection_head_trim_widths = source.fiber_connection_head_trim_widths.value;
        result.contour_include_holes = source.fiber_contour_include_holes.value;
        result.contour_allow_partial_holes = source.fiber_contour_allow_partial_holes.value;
        result.contour_count = std::max(0, source.outer_reinforced_perimeters_counts.value);
        result.contour_material = unsigned(std::max(1, source.reinforced_perimeters_filament.value));
        result.contour_boundary_clearance_mm = source.fiber_contour_boundary_clearance.value;
        result.contour_bend_radius_mm = source.fiber_contour_bend_radius.value;
        result.contour_min_speed_mm_s = source.fiber_contour_min_speed.value;
        result.contour_max_speed_mm_s = source.fiber_contour_max_speed.value;
        result.contour_acceleration_mm_s2 = source.fiber_contour_acceleration.value;
        result.contour_feed_ratio = source.fiber_contour_feed_ratio.value;
        result.contour_feed_correction = correction_for(result.contour_material);
        result.finish_overlap_length_mm = source.fiber_finish_overlap_length.value;
        validate_fiber_process_config(result, FiberPathPurpose::Contour, FiberFinishStrategy::LoopOverlap);
        validate_fiber_process_config(result, FiberPathPurpose::Contour, FiberFinishStrategy::TangentExtension);
        result.contour_flow = flow_for(result.contour_material);
    }
    if (result.infill_enabled) {
        result.infill_pattern = source.reinforced_infill_pattern.value;
        if (!concentric) result.infill_bend_radius_mm = source.fiber_infill_bend_radius.value;
        if (concentric) {
            result.concentric_corner_stabilization_length_mm = source.fiber_concentric_corner_stabilization_length.value;
        } else {
            result.corner_stabilization_length_mm = source.fiber_corner_stabilization_length.value;
        }
        if (result.infill_pattern != ipRectilinear && result.infill_pattern != ipConcentric)
            throw std::runtime_error("Continuous fiber infill supports only rectilinear and concentric patterns");
        if (result.infill_pattern==ipRectilinear)
            result.rectilinear_angle_radians=fiber_infill_angle_for_layer(
                source.fiber_infill_angle_sequence.value,layer_id,size_t(result.infill_layer_interval));
        if (!std::isfinite(source.reinforced_infill_density.value))
            throw std::runtime_error("reinforced_infill_density must be finite");
        result.infill_density = std::clamp(source.reinforced_infill_density.value, 0.0, 100.0);
        if (concentric) validate_fiber_process_config(result, FiberPathPurpose::Contour, FiberFinishStrategy::LoopOverlap);
        if (!concentric) {
            result.infill_material = unsigned(std::max(1, source.reinforced_infill_filament.value));
            result.infill_min_speed_mm_s = source.fiber_infill_min_speed.value;
            result.infill_max_speed_mm_s = source.fiber_infill_max_speed.value;
            result.infill_acceleration_mm_s2 = source.fiber_infill_acceleration.value;
            result.infill_feed_ratio = source.fiber_infill_feed_ratio.value;
            result.infill_turn_feed_multiplier = source.fiber_infill_turn_feed_multiplier.value;
            result.infill_feed_correction = correction_for(result.infill_material);
            validate_fiber_process_config(result, FiberPathPurpose::Infill, FiberFinishStrategy::TangentExtension);
            result.infill_flow = flow_for(result.infill_material);
        }
    }
    return result;
}

void validate_continuous_fiber_region_config(const PrintConfig& print_config,
    const PrintRegionConfig& region_config, double layer_height)
{
    if (continuous_fiber_enabled(region_config))
        resolve_region_fiber_config(print_config, region_config, layer_height, 0);
}

ContinuousFiberConfig resolve_continuous_fiber_config(const Layer& layer, const LayerRegion& region)
{
    auto result=resolve_region_fiber_config(layer.object()->print()->config(), region.region().config(),
        layer.height, layer.id());
    result.geometry_context=layer.object()->fiber_geometry_context();
    return result;
}

ContinuousFiberConfig resolve_fiber_calibration_config(const PrintConfig& print,
    const PrintRegionConfig& region, unsigned slot, double layer_height,
    double height, double length, double speed, double extra, FiberPathPurpose purpose)
{
    PrintRegionConfig sample = region;
    const bool contour = purpose == FiberPathPurpose::Contour;
    sample.generate_reinforced_perimeters.value = contour;
    sample.generate_reinforced_infills.value = !contour;
    sample.fiber_contour_layer_interval.value = 1;
    sample.reinforced_perimeters_filament.value = int(slot + 1);
    sample.fiber_infill_layer_interval.value = 1;
    sample.reinforced_infill_pattern.value = ipRectilinear;
    sample.reinforced_infill_filament.value = int(slot + 1);
    sample.fiber_z_hop_height.value = height;
    sample.fiber_landing_length.value = length;
    sample.fiber_landing_speed.value = speed;
    sample.fiber_prefeed_extra_length.value = extra;
    return resolve_region_fiber_config(print, sample, layer_height, 3);
}

} // namespace Slic3r
