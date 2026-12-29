#pragma once

#include <libslicer/types/Config.hpp>
#include <libslicer/types/Mesh.hpp>
#include <libslicer/types/Toolpath.hpp>

#include <array>
#include <functional>

namespace libslicer {

struct SliceFacetLabelRoot
{
    std::uint32_t triangle_index{0};
    std::uint32_t bitstream_start_index{0};
};

struct SliceFacetLabels
{
    std::vector<SliceFacetLabelRoot> roots;
    std::vector<std::uint8_t> bitstream;

    bool empty() const noexcept { return roots.empty() && bitstream.empty(); }
    bool valid() const noexcept { return roots.empty() == bitstream.empty(); }
};

enum class SliceVolumeRole
{
    ModelPart,
    SupportEnforcer,
    SupportBlocker,
    NegativeVolume,
    ParameterModifier
};

struct SliceVolumeInput
{
    std::vector<SliceVertex> vertices;
    std::vector<SliceTriangle> triangles;
    int default_filament_slot{1};
    SliceFacetLabels facet_labels;
    SliceVolumeRole role{SliceVolumeRole::ModelPart};
    std::string project_semantics;
    std::string surface_annotations;
    bool inherit_object_filament{false};
    // Native volume-local to object-local transform. Keep facet topology local,
    // including mirrored and nonuniformly scaled parts.
    std::array<double, 16> local_transform{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
};

enum class FiberMaskShape { Box, Cylinder, Sphere };

// A centered primitive in its local frame, attached to one SliceObjectInput.
// Only in-memory volume inputs support masks. File inputs with masks are rejected.
// Regions use native modifier precedence: later masks override earlier masks
// where they intersect; unspecified settings inherit the underlying region.
struct SliceFiberMaskInput
{
    // Nonempty and unique within the owning object, including disabled masks.
    std::string id;
    FiberMaskShape shape{FiberMaskShape::Box};
    // Box: XYZ lengths. Cylinder: matching XY diameters and Z height.
    // Sphere: matching XYZ diameters. All sizes are positive finite millimeters.
    std::array<double, 3> dimensions_mm{1.0, 1.0, 1.0};
    // Row-major rigid affine transform from mask-local to object coordinates.
    // Scale belongs in dimensions_mm; the object's parent transform may scale
    // or mirror both the model and masks together.
    std::array<double, 16> mask_to_object{
        1.0, 0.0, 0.0, 0.0,
        0.0, 1.0, 0.0, 0.0,
        0.0, 0.0, 1.0, 0.0,
        0.0, 0.0, 0.0, 1.0};
    // Disabled masks still validate ID, shape, dimensions and local pose, but
    // do not validate settings or produce a native modifier.
    bool enabled{true};
    // Partial serialized patch restricted to ConfigScope::FiberMask parameters.
    std::vector<std::pair<std::string, std::string>> settings;
    std::string name; // Optional editor label, retained by editable project export.
};

// Dimensions and transformed coordinates are limited to 1,000,000 mm.
// Curved masks use the configured resolution and reject tessellation finer
// than 2*pi/1024 radians or meshes exceeding 1,000,000 triangles.
// Effective mask regions currently reject infill_combination, interface_shells
// and infill_only_where_needed; invalid inputs return slice diagnostics.

struct SliceObjectInput
{
    // File input remains available for compatibility. New document slicing
    // uses immutable in-memory volumes so transforms and facet annotations are
    // not discarded through an STL intermediate. Exactly one of model_path or
    // volumes must be populated.
    std::string model_path;
    std::vector<std::string> support_enforcer_paths;
    std::string name;
    std::array<double, 16> transform{
        1.0, 0.0, 0.0, 0.0,
        0.0, 1.0, 0.0, 0.0,
        0.0, 0.0, 1.0, 0.0,
        0.0, 0.0, 0.0, 1.0};
    std::vector<SliceVolumeInput> volumes;
    std::vector<SliceFiberMaskInput> fiber_masks;
    std::string project_semantics;
    int default_filament_slot{0};
};

enum class OutputArtifactOwnership
{
    // Created because no output path was requested. The consumer must retain
    // it while needed and remove it when the last preview releases it.
    LibraryTemporary,
    // Written to a path explicitly supplied by the caller. The library never
    // removes this path.
    CallerOwned
};

struct OutputArtifact
{
    std::string path;
    OutputArtifactOwnership ownership{OutputArtifactOwnership::CallerOwned};
};

struct SliceRequest
{
    // Project/default material and plate semantics are immutable request inputs.
    std::string project_semantics;
    int default_filament_slot{1};
    // Each support mesh is associated with exactly one printable object.
    std::vector<SliceObjectInput> objects;
    ConfigSnapshot config;
    std::string output_gcode_path;
    // A sliced G-code 3MF is a packaged print job containing the generated
    // G-code and its slicing metadata. Supplying a path also enables it.
    bool generate_gcode_3mf{false};
    std::string output_gcode_3mf_path;
    bool center_on_build_plate{true};
    bool generate_preview{true};
};

struct SliceSummary
{
    double estimated_time_seconds{0.0};
    double filament_used_mm{0.0};
    double filament_weight_g{0.0};
    std::size_t layer_count{0};
    std::size_t logical_motion_count{0};
    std::size_t render_segment_count{0};
};

struct SliceDiagnostic
{
    std::string code;
    std::string message;
    bool warning{false};
    std::string option_key;
};

// Views are valid only for the synchronous callback invocation. Layer counts
// describe the current object's infill work, not a time estimate or all objects.
struct SliceProgress
{
    float progress{0.0f};
    std::string_view stage;
    std::size_t completed_layers{0};
    std::size_t total_layers{0};
    std::string_view detail;
};

struct SliceCallbacks
{
    std::function<void(float progress, std::string_view stage)> progress;
    std::function<bool()> is_cancelled;
    // Optional richer notification; when set it replaces the legacy progress
    // callback. Source strings remain untranslated for the consumer's locale.
    std::function<void(const SliceProgress&)> progress_details;
};

struct SliceResult
{
    bool success{false};
    bool cancelled{false};
    OutputArtifact output;
    OutputArtifact gcode_3mf;
    SliceSummary summary;
    ToolpathPreviewPtr preview;
    std::vector<SliceDiagnostic> diagnostics;

    explicit operator bool() const noexcept { return success; }
};

struct GCodePreviewRequest
{
    std::string gcode_path;
};

struct GCodePreviewResult
{
    bool success{false};
    bool cancelled{false};
    ToolpathPreviewPtr preview;
    std::vector<SliceDiagnostic> diagnostics;

    explicit operator bool() const noexcept { return success; }
};

} // namespace libslicer
