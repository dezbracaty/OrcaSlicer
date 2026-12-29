#pragma once

#include <libslicer/types/Config.hpp>

namespace libslicer {

// Stable IDs and presentation order for the editable FFF catalog.
// Use Config::settings() to apply live visibility, level and scope.
LIBSLICER_API const std::vector<SettingPage>& preset_settings_layout();

class LIBSLICER_API Config final
{
public:
    static Config defaults();

    // Edit a scoped patch over an immutable baseline. Unedited values inherit;
    // setting a value explicitly records it even when it equals the baseline.
    static Config for_overrides(const ConfigSnapshot& base, ConfigScope scope);
    // A parent object is supplied for a part, even if the object has no overrides.
    static Config for_project_overrides(const ConfigSnapshot& base, std::string_view plate,
        std::string_view target, std::optional<std::string_view> parent_object = std::nullopt);
    // Replace the patch atomically. The JSON object uses serialized string values
    // and remains compatible with existing App mask documents.
    SettingsResult load_overrides(std::string_view payload);
    std::string serialize_overrides() const;
    std::vector<std::pair<std::string, std::string>> overrides() const;

    Config(const Config&);
    Config(Config&&) noexcept;
    Config& operator=(const Config&);
    Config& operator=(Config&&) noexcept;
    ~Config();

    // Full display snapshot. Call once when initializing or rebuilding a view.
    std::vector<SettingItem> settings() const;
    std::vector<SettingItem> settings(ConfigScope scope) const;

    // Successful edits return only items whose current display state changed.
    SettingsResult set(std::string_view key, std::string_view serialized_value);
    SettingsResult set(ConfigScope scope, std::string_view key, std::string_view serialized_value);
    SettingsResult apply_patch(const std::vector<std::pair<std::string, std::string>>& patch);
    SettingsResult apply_patch(ConfigScope scope,
        const std::vector<std::pair<std::string, std::string>>& patch);
    // In an override context, remove the override and inherit the baseline.
    SettingsResult reset(std::string_view key);
    std::vector<ConfigDiagnostic> validate() const;
    ConfigSnapshot snapshot() const;

private:
    Config();
    explicit Config(std::vector<std::pair<std::string, std::string>> baseline);
    void load_native_overrides(const std::vector<std::pair<std::string, std::string>>& values);

    class Impl;
    std::unique_ptr<Impl> impl_;
    friend class Library;
};

} // namespace libslicer
