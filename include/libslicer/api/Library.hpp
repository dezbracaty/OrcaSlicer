#pragma once

#include <libslicer/api/Calibration.hpp>
#include <libslicer/api/Config.hpp>
#include <libslicer/types/Project.hpp>
#include <libslicer/types/Slice.hpp>

namespace libslicer {

LIBSLICER_API const char* version() noexcept;

struct LibraryOptions
{
    // Empty in production: Library locates the resources installed with it.
    // Tests and SDK embedding may provide an explicit libslicer resource root.
    std::string resource_directory;
    std::vector<std::string> vendors;
    // Optional writable root for Orca user presets, separate from slice work files.
    std::string user_preset_directory;
    // Writable selection state. An empty path disables selection persistence.
    // User presets default to the user subdirectory when no override is supplied.
    std::string config_directory;
};

// OnDemand retains the complete system/user printer catalog, but loads a
// vendor's process and filament presets only when a configuration needs them.
// Like the existing Library API, operations on one instance are serialized by
// its caller. The original open overload retains eager loading and diagnostics.
enum class PresetLoadingMode { Eager, OnDemand };

struct ConfigCreateResult
{
    bool success{false};
    ResolvedSelection selection;
    std::vector<PresetOption> compatible_processes;
    std::vector<PresetOption> compatible_filaments;
    std::vector<ConfigDiagnostic> diagnostics;
    std::unique_ptr<Config> config;

    explicit operator bool() const noexcept { return success; }
};

LIBSLICER_API std::string encode_project_object_semantics(const ProjectObject&);
LIBSLICER_API std::string encode_project_part_semantics(const ProjectPart&);
LIBSLICER_API std::string encode_project_part_annotations(const ProjectPart&);
LIBSLICER_API std::string encode_project_plate_semantics(const ProjectPlate&);
// Restore the library-owned DB semantic payload without duplicating its
// versioned format or native parameter rules in application code.
LIBSLICER_API ProjectObject decode_project_object_semantics(std::string_view);
LIBSLICER_API ProjectPart decode_project_part_semantics(std::string_view, std::string_view annotations = {});
LIBSLICER_API ProjectPlate decode_project_plate_semantics(std::string_view);
LIBSLICER_API SettingsResult edit_project_override(const ConfigSnapshot& base,
    std::string_view plate, std::string& target, std::optional<std::string_view> parent_object,
    std::string_view key, std::optional<std::string_view> value);

// Read the active material values without falling back to another slot.
LIBSLICER_API std::vector<FilamentSlotSetting> filament_slot_settings(
    const ConfigSnapshot& configuration, std::size_t slot_index);
LIBSLICER_API std::string remove_project_filament_references(
    std::string_view payload, std::string_view scope, std::size_t removed_slot);
LIBSLICER_API std::string synchronize_project_model_materials(
    std::string_view semantics, std::string_view scope, std::size_t filament_count);
// Call only when the machine/material domain changes, before publishing the
// new configuration to consumers. Preserves unrelated semantics and applicable
// manual bindings; stale bindings inherit target_config. Does not repair slice
// requests or user edits. Malformed semantics/invalid snapshots throw.
LIBSLICER_API std::string synchronize_project_plate_materials(
    std::string_view semantics, const ConfigSnapshot& target_config,
    std::vector<ConfigDiagnostic>* diagnostics = nullptr, bool update_print_sequence = false,
    bool reset_single_tool_mapping = false);
class LIBSLICER_API Library final
{
public:
    static std::unique_ptr<Library> open(const LibraryOptions& options = {},
                                         std::vector<ConfigDiagnostic>* diagnostics = nullptr);
    static std::unique_ptr<Library> open(const LibraryOptions& options,
                                       PresetLoadingMode mode,
                                       std::vector<ConfigDiagnostic>* diagnostics = nullptr);

    Library(const Library&) = delete;
    Library(Library&&) noexcept;
    Library& operator=(const Library&) = delete;
    Library& operator=(Library&&) noexcept;
    ~Library();

    const std::string& resource_directory() const noexcept;
    const std::vector<MachineModelOption>& machine_models() const noexcept;
    std::vector<MachineModelOption> project_machine_models() const;
    const std::vector<BuildPlateOption>& build_plate_options() const noexcept;
    std::vector<PresetOption> printer_presets(std::string_view model, std::string_view variant) const;
    ConfigCreateResult create_config(const ConfigSelection& selection) const;
    ConfigActivationResult activate_config(
        const ConfigSelection& selection,
        const std::vector<std::pair<std::string, std::string>>& patch = {});
    PrinterSwitchReview review_printer_switch(const ConfigSelection& target, bool after_save = false) const;
    PrinterSwitchSaveResult save_printer_switch_preset(
        std::uint64_t expected_revision, PrinterSwitchPreset type, std::string_view save_name,
        bool validate_only = false, std::string_view source_preset_id = {});
    // Save changes to the selected user preset, or save a copy under a new name.
    // A filament request targets one slot. Validation never writes or changes the active configuration.
    PrinterSwitchSaveResult save_preset(std::uint64_t expected_revision, PrinterSwitchPreset type,
        PresetSaveMode mode, std::string_view name, std::optional<std::size_t> filament_slot = {},
        bool validate_only = false, bool overwrite_confirmed = false);
    PrinterSwitchResult prepare_printer_switch(
        const ConfigSelection& target, std::uint64_t expected_revision,
        const std::vector<PrinterSwitchDecision>& decisions,
        const std::vector<std::pair<std::string, std::string>>& project_overrides = {});
    // Prepares a candidate without installing it or writing user selections.
    PrinterSwitchResult prepare_startup_configuration(const ConfigSelection& fallback);
    // Call after the host commits the edit. The previous installed snapshot,
    // when supplied, updates that printer's memory in the same write.
    SelectionSaveResult save_user_selection(
        const ConfigurationState& current, const SelectionSaveOptions& options = {});
    std::optional<ActiveConfigView> active_config() const;
    std::optional<ConfigSnapshot> active_config_snapshot() const;
    SettingsResult apply_active_config_patch(
        const std::vector<std::pair<std::string, std::string>>& patch);
    SettingsResult apply_active_filament_patch(std::size_t slot_index, std::uint64_t expected_revision,
        const std::vector<std::pair<std::string, std::string>>& patch);
    SettingsResult set_active_config_value(std::string_view key, std::string_view value);
    SettingsResult reset_active_config_value(std::string_view key);
    // Discard edits to the selected native preset. Filament requires an explicit
    // zero-based slot; all references to that preset are restored together.
    // Project palette/mapping and edits to other presets are preserved.
    ConfigActivationResult restore_active_preset(SettingGroup group,
        std::optional<std::size_t> filament_slot = std::nullopt);
    ConfigActivationResult set_active_filament_preset(
        std::size_t slot_index, std::string_view preset_id);
    ConfigActivationResult resize_active_filament_slots(std::size_t slot_count);
    ConfigActivationResult add_active_filament(std::size_t physical_tool, std::string_view preset_id = {});
    ConfigurationState prepare_filament_removal(std::size_t slot_index,
        std::uint64_t expected_revision, std::vector<ConfigDiagnostic>& diagnostics);
    SettingsResult set_active_filament_color(std::size_t slot_index, Rgba8 color);
    std::vector<ConfigDiagnostic> validate_active_config() const;
    SliceResult slice(const SliceRequest& request, const SliceCallbacks& callbacks = {}) const;
    // Manual calibration mirrors the original calib_dlg -> Plater entries.
    std::vector<CalibMode> calibration_modes() const;
    CalibrationPrepareResult prepare_calibration(const CalibrationRequest& request,
        const SliceCallbacks& callbacks = {}) const;
    SliceResult slice_calibration(const CalibrationTask& task, std::size_t plate_index,
        const CalibrationOutputOptions& output, const SliceCallbacks& callbacks = {}) const;
    GCodePreviewResult load_gcode_preview(const GCodePreviewRequest& request,
                                          const SliceCallbacks& callbacks = {}) const;
    ProjectWriteResult write_project(const ProjectWriteRequest&, const SliceCallbacks& = {}) const;
    ProjectImportResult import_project(const ProjectImportRequest& request,
                                       const SliceCallbacks& callbacks = {}) const;
    ProjectReadResult read_project(const ProjectReadRequest&, const SliceCallbacks& = {}) const;
    ProjectReadResult read_project(const ProjectReadRequest&, const SliceCallbacks&,
        const ProjectDecisionCallback&) const;
    // Explicit mapping returns geometry in target_config's material domain.
    // It never returns the source read's configuration-install candidate.
    ProjectReadResult remap_project_materials(const ProjectReadResult&,
        const std::vector<unsigned>& source_to_target_one_based,
        const ConfigSnapshot& target_config, const SliceCallbacks& = {}) const;
    std::optional<ProjectMachine> active_project_machine() const;
    std::uint64_t configuration_revision() const noexcept;
    ConfigurationState capture_configuration() const;
    ConfigurationInstallResult install_configuration(const ConfigurationState&, std::uint64_t expected_revision);

private:
    Library();
    PrinterSwitchSaveResult save_preset_impl(std::uint64_t expected_revision, PrinterSwitchPreset type,
        std::string_view name, bool validate_only, std::string_view source_preset_id,
        std::optional<PresetSaveMode> mode, std::optional<std::size_t> filament_slot, bool overwrite_confirmed);
    SliceResult slice_impl(const SliceRequest& request, const SliceCallbacks& callbacks,
        const CalibrationTask* calibration, std::size_t plate_index) const;

    class Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace libslicer
