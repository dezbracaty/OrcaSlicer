#pragma once

#include <libslicer/types/Configuration.hpp>
#include <libslicer/types/Slice.hpp>
#include <libslicer/types/Toolpath.hpp>

#include <functional>

namespace libslicer {

struct ProjectImportVertex
{
    float x{0.0f};
    float y{0.0f};
    float z{0.0f};
};

struct ProjectImportTriangle
{
    std::uint32_t vertex_a{0};
    std::uint32_t vertex_b{0};
    std::uint32_t vertex_c{0};
};

// Compact split-tree annotation used by Orca/Bambu facet painting. Label 0
// means the volume default; positive labels are one-based filament indices.
struct ProjectImportFacetLabelRoot
{
    std::uint32_t triangle_index{0};
    std::uint32_t bitstream_start_index{0};
};

struct ProjectImportFacetLabels
{
    std::vector<ProjectImportFacetLabelRoot> roots;
    std::vector<std::uint8_t> bitstream;

    bool empty() const noexcept { return roots.empty() || bitstream.empty(); }
};

enum class ProjectImportPartRole
{
    Model,
    SupportEnforcer,
    SupportBlocker
};

struct ProjectImportPart
{
    std::string id;
    std::string name;
    ProjectImportPartRole role{ProjectImportPartRole::Model};
    // Row-major affine matrix. Coordinates and translations use millimetres.
    std::array<double, 16> local_transform{
        1.0, 0.0, 0.0, 0.0,
        0.0, 1.0, 0.0, 0.0,
        0.0, 0.0, 1.0, 0.0,
        0.0, 0.0, 0.0, 1.0};
    std::string filament_id;
    std::vector<ProjectImportVertex> vertices;
    std::vector<ProjectImportTriangle> triangles;
    ProjectImportFacetLabels facet_labels;
};

struct ProjectImportInstance
{
    std::string name;
    // Row-major affine matrix. Coordinates and translations use millimetres.
    std::array<double, 16> transform{
        1.0, 0.0, 0.0, 0.0,
        0.0, 1.0, 0.0, 0.0,
        0.0, 0.0, 1.0, 0.0,
        0.0, 0.0, 0.0, 1.0};
    bool printable{true};
};

struct ProjectImportObject
{
    std::string id;
    std::string name;
    std::vector<ProjectImportPart> parts;
    std::vector<ProjectImportInstance> instances;
};

struct ProjectImportColor
{
    float red{0.8f};
    float green{0.8f};
    float blue{0.8f};
    float alpha{1.0f};
};

struct ProjectImportFilament
{
    std::string id;
    std::string preset_id;
    std::string name;
    std::string vendor;
    std::string material_type;
    ProjectImportColor color;
};

struct ProjectImportRequest
{
    std::string path;
};

struct ProjectImportResult
{
    bool success{false};
    bool cancelled{false};
    std::vector<ProjectImportObject> objects;
    std::vector<ProjectImportFilament> filaments;
    std::vector<SliceDiagnostic> diagnostics;

    explicit operator bool() const noexcept { return success; }
};

using ProjectSettings = std::vector<std::pair<std::string, std::string>>;
enum class ProjectReadMode { Geometry, Project };
enum class ProjectContainerKind { Model, Project, GCodeJob };
enum class ProjectPartRole { Model, NegativeVolume, ParameterModifier, SupportEnforcer, SupportBlocker };
enum class ProjectDecisionKind {
    LegacyInfillRotation, ConvertMeters, ConvertInches,
    MultipartObject, ScaleOversizedInstance
};
enum class ProjectDecisionAnswer { Yes, No, Cancel };
struct ProjectDecision {
    ProjectDecisionKind kind;
    std::size_t object_index{std::size_t(-1)}, instance_index{std::size_t(-1)};
    std::string message;
};
// Called synchronously on the read thread. Do not reenter this Library or its
// owning executor while waiting for a GUI answer. The caller owns cancellation
// and wakeup of any such wait; external cancellation is checked before/after it.
using ProjectDecisionCallback = std::function<ProjectDecisionAnswer(const ProjectDecision&)>;
// Snapshot before this operation. Project mode performs the native logical
// reset first; if reset changes the bed, its geometry/dimensions are rebuilt
// from the reset printer using this snapshot's axes length.
struct ProjectBedContext {
    double minimum_x{0}, minimum_y{0}, maximum_x{0}, maximum_y{0};
    bool current_plate_empty{true};
    // Native Bed3D position; Project reset selects plate zero.
    PrintableAreaPoint shape_position_mm{0,0};
    // Transformed per-instance convex hulls, in native world millimetres.
    std::vector<std::vector<PrintableAreaPoint>> occupied_hulls;
    // Captured native PartPlateList dimensions, if the caller has an existing
    // GUI bed. Otherwise derived with Bed3D's axes/bounds and int conversion.
    std::optional<std::array<int,3>> native_plate_size;
    std::optional<float> axes_length_mm;
};
struct ProjectDiagnostic {
    std::string severity, code, context, message;
};
struct ProjectMesh {
    std::vector<ProjectImportVertex> vertices;
    std::vector<ProjectImportTriangle> triangles;
};
struct ProjectLayerRange {
    double minimum_z{0}, maximum_z{0};
    ProjectSettings settings;
};
struct ProjectBrimPoint { float x{0}, y{0}, z{0}, head_front_radius{0}; };
struct ProjectCustomGCode {
    double print_z{0}; int type{0}; int filament_slot{0};
    std::string color, extra;
};
struct ProjectPart {
    std::string id, name;
    ProjectPartRole role{ProjectPartRole::Model};
    std::array<double,16> local_transform{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    int default_filament_slot{0};
    bool explicit_filament_binding{false};
    bool inherit_project_filament{false}; // GeoPlatform project-default vs object-default binding.
    std::shared_ptr<const ProjectMesh> mesh;
    ProjectSettings settings;
    SliceFacetLabels material_facets, support_facets, seam_facets, fuzzy_skin_facets;
};
struct ProjectInstance {
    std::string id, name, plate_id;
    std::array<double,16> transform{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    bool printable{true};
    std::vector<SliceFiberMaskInput> fiber_masks;
};
struct ProjectObject {
    std::string id, name;
    int default_filament_slot{0};
    ProjectSettings settings;
    std::vector<ProjectLayerRange> layer_ranges;
    std::vector<double> layer_height_profile;
    std::vector<ProjectBrimPoint> brim_points;
    std::vector<ProjectPart> parts;
    std::vector<ProjectInstance> instances;
};
struct ProjectPlate {
    std::string id, name;
    int native_plate_index{0};
    bool locked{false};
    ProjectSettings settings;
    int custom_gcode_mode{0};
    std::vector<ProjectCustomGCode> custom_gcodes;
    std::array<double,3> origin_mm{0,0,0};
    std::array<int,3> native_size_mm{0,0,0};
    // Original no-model job validity is independent of a drawable preview.
    // Model projects keep G-code bytes as attachments with this flag false.
    bool slice_result_valid{false};
    std::string gcode;
    ToolpathPreviewPtr preview;
};
struct ProjectMachine { MachineModelOption model; MachineVariantOption variant; bool project_local{false}; };
struct ProjectScene {
    ProjectContainerKind kind{ProjectContainerKind::Model};
    ProjectReadMode mode{ProjectReadMode::Geometry};
    std::string producer, version;
    std::vector<ProjectObject> objects;
    std::vector<ProjectPlate> plates;
    std::vector<FilamentSlotInfo> source_filaments;
    std::size_t active_plate_index{0};
    bool preview_only{false};
    int default_filament_slot{1}; // Application project fallback, independent of object overrides.
};
// Editable model/project export. Instances with a plate ID use plate-local
// matrices; unassigned instances retain world placement, as read_project returns.
// STL contains positive/negative CSG
// results only; 3MF retains all part roles, annotations and configurations.
enum class ModelFileFormat { Stl, ThreeMf };
struct ProjectWriteRequest {
    std::string path;
    ModelFileFormat format{ModelFileFormat::ThreeMf};
    ProjectScene scene;
    ConfigSnapshot config;
};
struct ProjectWriteResult {
    bool success{false}, cancelled{false};
    std::string path;
    std::vector<ProjectDiagnostic> diagnostics;
    explicit operator bool() const noexcept { return success; }
};
class LIBSLICER_API ConfigurationState final {
public:
    ConfigurationState();
    bool valid() const noexcept;
    const ActiveConfigView& view() const;
    const ProjectMachine& machine() const;
    ConfigSnapshot snapshot() const;
private:
    class Impl;
    std::shared_ptr<Impl> impl_;
    std::uint64_t captured_revision_{0};
    std::size_t filament_color_cursor_{0};
    std::weak_ptr<const void> capture_origin_;
    friend class Library;
};
struct ProjectReadRequest {
    std::string path;
    ProjectReadMode mode{ProjectReadMode::Geometry};
    // Transitional source compatibility. Unknown settings never need consent;
    // the legacy true value supplies Yes only if no typed callback is supplied.
    bool accept_legacy_infill_rotation_fix{false};
    bool accept_unknown_settings{false};
    std::optional<ConfigurationState> configuration;
    std::optional<ProjectBedContext> bed;
    std::optional<std::size_t> filament_color_cursor;
};
struct ProjectReadResult {
    bool success{false}, cancelled{false};
    std::shared_ptr<const ProjectScene> scene;
    ConfigurationState configuration;
    std::vector<ProjectDiagnostic> diagnostics;
    std::vector<std::string> required_decisions;
    std::vector<std::string> ignored_settings;
    // Document lifecycle follows the entry, configuration follows load_files.
    bool replace_document{false}, load_config{false}, configuration_changed{false};
    std::uint64_t configuration_revision{0};
    std::size_t filament_color_cursor{0};
    explicit operator bool() const noexcept { return success; }
};
struct ConfigurationInstallResult {
    bool success{false};
    std::uint64_t revision{0};
    ConfigurationState previous;
    std::vector<ConfigDiagnostic> diagnostics;
    explicit operator bool() const noexcept { return success; }
};
struct PrinterSwitchResult {
    ConfigurationState configuration;
    std::vector<ConfigDiagnostic> diagnostics;
    explicit operator bool() const noexcept { return configuration.valid(); }
};
struct SelectionSaveOptions {
    std::optional<ConfigurationState> previous;
    bool remember_current_palette{true};
    bool remember_previous_palette{true};
};
struct SelectionSaveResult {
    bool success{false};
    std::vector<ConfigDiagnostic> diagnostics;
    explicit operator bool() const noexcept { return success; }
};

} // namespace libslicer
