#pragma once

#include <libslicer/types/Config.hpp>

#include <array>
#include <cstdint>

namespace libslicer {

struct PrintableAreaPoint
{
    double x{0.0};
    double y{0.0};
};

struct ToolOnlyRegion
{
    std::vector<PrintableAreaPoint> outline;
    std::vector<std::vector<PrintableAreaPoint>> holes;
};

struct MachineVariantOption
{
    std::string id;
    std::string name;
    double nozzle_diameter{0.0};
    double printable_width{0.0};
    double printable_depth{0.0};
    double printable_height{0.0};
    std::size_t physical_tool_count{1};
    bool variable_filament_slots{false};
    bool filament_slots_bound_to_physical_tools{false};
    std::size_t max_filament_slots{1};
    std::vector<int> toolhead_filament_capacity;
    std::vector<PrintableAreaPoint> printable_area;
    std::string printer_preset_id;
    // Exclusive XY regions in plate millimetres, indexed by physical tool.
    std::array<std::vector<ToolOnlyRegion>, 2> tool_only_regions;
};

struct MachineModelOption
{
    std::string id;
    std::string vendor_id;
    std::string name;
    std::string family;
    std::string cover_image_path;
    std::string bed_model_path;
    std::string bed_texture_path;
    std::vector<MachineVariantOption> variants;
};

struct BuildPlateOption
{
    std::string value;
    std::string name;
    std::string image_path;
};

struct PresetOption
{
    std::string id;
    std::string name;
    bool is_default{false};
};

struct ConfigSelection
{
    std::string machine_model_id;
    std::string machine_variant_id;
    std::string process_preset_id;
    std::vector<std::string> filament_preset_ids;
    // Optional physical tool IDs, one per material. Never inferred from material type.
    std::vector<unsigned> filament_physical_tools;
    std::string printer_preset_id;
};

struct ResolvedSelection
{
    std::string machine_model_id;
    std::string machine_variant_id;
    std::string printer_preset_id;
    std::string process_preset_id;
    std::vector<std::string> filament_preset_ids;
    std::vector<unsigned> filament_physical_tools;
};

struct Rgba8
{
    std::uint8_t red{0};
    std::uint8_t green{0};
    std::uint8_t blue{0};
    std::uint8_t alpha{255};
};

struct FilamentSlotInfo
{
    std::size_t index{0};
    std::string preset_id;
    std::string preset_name;
    std::string vendor;
    std::string material_type;
    Rgba8 color;
    double diameter_mm{1.75};
    std::size_t physical_tool_index{0};
    std::string physical_tool_name;
    std::string physical_tool_role;
    std::string physical_tool_side;
    double nozzle_diameter_mm{0.0};
    std::vector<PresetOption> compatible_presets;
    bool preset_modified{false};
};

struct ActiveConfigView
{
    std::uint64_t revision{0};
    ResolvedSelection selection;
    std::vector<PresetOption> compatible_processes;
    std::vector<PresetOption> compatible_filaments;
    std::vector<SettingItem> settings;
    std::vector<FilamentSlotInfo> filament_slots;
    std::vector<std::string> modified_process_keys;
    bool printer_preset_modified{false};
    std::vector<std::string> modified_printer_keys;
    // Indexed by logical filament slot, matching filament_slots.
    std::vector<std::vector<std::string>> modified_filament_keys;
    bool valid() const noexcept { return revision != 0; }
};

struct ConfigActivationResult
{
    bool success{false};
    ActiveConfigView view;
    std::vector<ConfigDiagnostic> diagnostics;

    explicit operator bool() const noexcept { return success; }
};

enum class PrinterSwitchPreset { Printer, Process, Filament };
enum class PresetSaveMode { Current, SaveAs };
enum class PrinterSwitchAction { Transfer, Discard, Cancel };

struct PrinterSwitchChange
{
    std::string key;
    std::string before;
    std::string after;
    bool transferable{false};
};

struct PrinterSwitchReview
{
    struct Preset {
        PrinterSwitchPreset type;
        std::string name;
        bool transfer_allowed;
        bool cancel_switch;
        bool save_as;
        std::vector<PrinterSwitchChange> changes;
    };
    std::uint64_t revision{0};
    std::vector<Preset> presets;
    std::vector<ConfigDiagnostic> diagnostics;
};

struct PrinterSwitchDecision
{
    PrinterSwitchPreset type;
    PrinterSwitchAction action;
};

struct PrinterSwitchSaveResult
{
    ActiveConfigView view;
    std::vector<ConfigDiagnostic> diagnostics;
    std::string overwrite_warning;
    explicit operator bool() const noexcept { return view.valid(); }
};

enum class FilamentSettingScope { Slot, Shared, ReadOnly, Unavailable };

struct FilamentSlotSetting {
    std::string key;
    FilamentSettingScope scope{FilamentSettingScope::Unavailable};
    std::string value;
    bool inherited{false};
};

} // namespace libslicer
