#ifndef slic3r_ContinuousFiberConfig_hpp_
#define slic3r_ContinuousFiberConfig_hpp_

#include "../Flow.hpp"
#include "FiberSource.hpp"
#include "../PrintConfig.hpp"

#include <array>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

namespace Slic3r {
inline constexpr int fiber_contour_depth_limit = 100;

class Layer;
class LayerRegion;
struct FiberPolicyBoundary;
struct FiberGeometryContext;

const std::array<std::string_view, 45>& fiber_mask_parameter_keys();
bool is_fiber_mask_parameter(std::string_view key);
bool is_fiber_execution_parameter(std::string_view key);

struct ContinuousFiberConfig {
    std::shared_ptr<const FiberGeometryContext> geometry_context;
    bool connect_adjacent_rings { false };
    double connection_tail_trim_widths {1.5};
    double connection_head_trim_widths {1.0};
    bool contour_enabled { false };
    bool contour_include_holes { true };
    bool contour_allow_partial_holes { false };
    bool infill_enabled { false };
    int contour_layer_interval { 1 };
    int infill_layer_interval { 1 };
    int contour_count { 0 };
    InfillPattern infill_pattern { ipRectilinear };
    double infill_density { 0.0 };
    std::optional<double> rectilinear_angle_radians;
    Flow contour_flow;
    Flow infill_flow;
    unsigned contour_material { 0 };
    unsigned infill_material { 0 };
    double minimum_path_length_mm { 0.0 };
    double cut_to_contact_length_mm { 0.0 };
    double prefeed_extra_length_mm { 0.0 };
    double prefeed_speed_mm_s { 10.0 };
    double z_hop_height_mm { 0.0 };
    double landing_length_mm { 2.0 };
    double landing_speed_mm_s { 3.0 };
    int adhesion_dwell_ms { 0 };
    double start_speed_mm_s { 10.0 };
    double start_stabilization_length_mm { 0.0 };
    double minimum_effective_length_mm { 0.0 };
    double finish_extension_length_mm { 0.0 };
    double outside_tolerance_mm2 { 0.01 };
    double contour_max_speed_mm_s { 10.0 };
    double infill_max_speed_mm_s { 10.0 };
    double contour_acceleration_mm_s2 { 300.0 };
    double infill_acceleration_mm_s2 { 300.0 };
    double contour_infill_clearance_mm { 0.0 };
    double resin_overlap_mm { 0.0 };
    // Independent line-feed model; Flow is geometry only.
    double contour_feed_ratio { 1.0 };
    double infill_feed_ratio { 1.0 };
    double infill_turn_feed_multiplier { 1.0 };
    double contour_feed_correction { 1.0 };
    double infill_feed_correction { 1.0 };
    double contour_boundary_clearance_mm { 0.0 };
    double contour_bend_radius_mm { 0.0 };
    double infill_bend_radius_mm { 0.0 };
    double corner_stabilization_length_mm { 0.0 }; // Rectilinear only.
    double concentric_corner_stabilization_length_mm { 0.0 };
    double contour_min_speed_mm_s { 3.0 };
    double infill_min_speed_mm_s { 3.0 };
    double corner_transition_length_mm { 5.0 };
    double speed_sampling_length_mm { 2.0 };
    double tail_min_speed_mm_s { 3.0 };
    double tail_max_speed_mm_s { 10.0 };
    double tail_speed_step_length_mm { 2.0 };
    double finish_overlap_length_mm { 0.0 };
    double finish_motion_speed_mm_s { 3.0 };

    bool enforce_policy_boundary { false };
    double policy_rounding_margin_mm { 0.0 };
    std::shared_ptr<const FiberPolicyBoundary> policy_boundary;

    bool enabled() const { return contour_enabled || infill_enabled; }
    bool concentric_infill() const { return infill_enabled && infill_pattern==ipConcentric && infill_density>0; }
    bool packed_rectilinear_infill() const {
        return infill_enabled && infill_pattern==ipRectilinear && infill_density==100 &&
            infill_bend_radius_mm>0 && contour_infill_clearance_mm==0;
    }
    bool contour_active_on_layer(size_t layer_id) const;
    bool infill_active_on_layer(size_t layer_id) const;
    bool active_on_layer(size_t layer_id) const;
};

inline bool is_rectilinear_fiber_infill(const ContinuousFiberConfig& config, FiberPathPurpose purpose)
{
    return purpose == FiberPathPurpose::Infill && config.infill_pattern == ipRectilinear;
}

bool fiber_concentric_uses_contour_process(const PrintRegionConfig& config);
// The returned configuration owns geometry/process only. Display cutoff N is
// retained by the caller. Concentric stability is applied only beyond that cutoff.
ContinuousFiberConfig fiber_ring_reference_config(const ContinuousFiberConfig& config);

bool continuous_fiber_enabled(const PrintRegionConfig& config);
bool continuous_fiber_active_on_layer(const PrintRegionConfig& config, size_t layer_id);
std::vector<double> parse_fiber_infill_angle_sequence(std::string_view serialized);
std::optional<double> fiber_infill_angle_for_layer(std::string_view serialized,
    size_t layer_id, size_t layer_interval);
// Map resin settings to the shared infill generator without inheriting sparse fill controls.
PrintRegionConfig resolve_resin_fill_config(const PrintRegionConfig& config);
Flow resin_infill_flow(const LayerRegion& region, double height, bool first_layer);
bool is_fiber_filament(const GCodeConfig& config, unsigned filament);
// Material indices, logical extruders and physical tool IDs are distinct.
bool has_fiber_tool(const GCodeConfig& config);
bool tool_accepts_process(const GCodeConfig& config, unsigned physical, const std::string& process);
void validate_material_tool_bindings(const GCodeConfig& config);

// Device protocols select command vocabulary, never an alternative geometry or
// speed algorithm. CFSYS uses the existing slicer's machine boundary scripts.
enum class FiberMachineProtocol { LinearE, Cfsys, P3SharedE };

struct ResolvedFiberTool {
    unsigned logical_filament_id;
    unsigned logical_extruder_id;
    unsigned physical_tool_id;
    double e_units_per_mm;
    FiberMachineProtocol protocol = FiberMachineProtocol::LinearE;
};
ResolvedFiberTool resolve_fiber_tool(const GCodeConfig& config, unsigned filament);
FiberMachineProtocol fiber_machine_protocol(const GCodeConfig& config);
void require_fiber_safe_script(const std::string& script, const char* name,
    FiberMachineProtocol protocol = FiberMachineProtocol::LinearE, bool expanded = false);
void validate_fiber_cut_event(const std::string& script,
    FiberMachineProtocol protocol = FiberMachineProtocol::LinearE);
// Validates common process values and only the requested path family.
enum class FiberFinishStrategy : uint8_t;
void validate_fiber_process_config(const ContinuousFiberConfig& config, FiberPathPurpose purpose, FiberFinishStrategy finish);
void validate_continuous_fiber_region_config(const PrintConfig& print_config,
    const PrintRegionConfig& region_config, double layer_height);
ContinuousFiberConfig resolve_continuous_fiber_config(const Layer& layer, const LayerRegion& region);
ContinuousFiberConfig resolve_fiber_calibration_config(const PrintConfig&, const PrintRegionConfig&,
    unsigned fiber_slot, double layer_height, double height, double length, double speed, double extra,
    FiberPathPurpose purpose);

} // namespace Slic3r

#endif
