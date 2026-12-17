"""Verify the compiled calibration methods against the pinned Orca source."""
import hashlib
import json
from pathlib import Path
import subprocess
import shutil
import re

root = Path(__file__).resolve().parents[2]
source_dir = root / "src/libslicer_api/orca"
origin = json.loads((source_dir / "origin.json").read_text(encoding="utf-8"))
copied = (source_dir / "PlaterCalibration.original.inc").read_text(encoding="utf-8")
def normalized_body(text):
    # Ignore line-ending and trailing-space differences from Git checkout.
    return "\n".join(line.rstrip() for line in text.splitlines()).strip() + "\n"


body = normalized_body(copied[copied.index(origin["start"]):])
assert hashlib.sha256(body.encode()).hexdigest() == origin["sha256_normalized_body"], "Original Plater reference changed"

# The copied GUI reference and the linked calibration kernels have separate
# historical sources. Source archives retain both checksum checks without Git.
def pinned_source(revision, path):
    if shutil.which("git"):
        proc = subprocess.run(["git", "-C", str(root), "show", f"{revision}:{path}"],
                              capture_output=True, check=False)
        if proc.returncode == 0:
            return proc.stdout.decode("utf-8").replace("\r\n", "\n")
    return None


for path, expected_hash in origin["algorithms"].items():
    algorithm = (root / path).read_text(encoding="utf-8")
    assert hashlib.sha256(algorithm.encode()).hexdigest() == expected_hash, f"Original algorithm changed: {path}"
    upstream = pinned_source(origin["algorithm_revision"], path)
    if upstream is not None:
        assert algorithm == upstream, f"Compiled algorithm differs from its pinned upstream: {path}"

text = pinned_source(origin["revision"], origin["path"])
if text is not None:
    expected = normalized_body(text[text.index(origin["start"]):text.index(origin["end_exclusive"])])
    assert body == expected, "Reference extraction differs from the original Plater.cpp"

def adapt_gui_access(text):
    """Exhaustive GUI removal / context substitutions; no numerical rewrites.

    Keep these rules explicit: a production edit outside this allowlist must
    fail the source check rather than be accepted by an updated output hash.
    """
    start = text.index("void Plater::_calib_pa_select_added_objects()")
    end = text.index("// Adjust settings for flowrate calibration", start)
    text = text[:start] + text[end:]
    start = text.index("    wxString calib_name;")
    end = text.index("    if (is_linear) {\n        if (pass == 1)", start)
    text = text[:start] + "    new_project();\n\n" + text[end:]
    text = text.replace('''        if (obj_idx == 0)
            sidebar().obj_list()->update_name_for_items();
        else
            sidebar().obj_list()->add_object_to_list(obj_idx);
''', "")
    text = text.replace('''    const auto canvas    = wxGetApp().plater()->canvas3D();
    auto&      selection = canvas->get_selection();''', "    auto& selection = m_selection;")
    lines = []
    for line in text.splitlines(keepends=True):
        stripped = line.strip()
        if stripped.startswith(("wxGetApp().get_tab(", "wxGetApp().mainframe->", "changed_objects(",
                                "wxBusyCursor ", "TransformationType ", "transformation_type.",
                                "_calib_pa_select_added_objects();", "std::vector<size_t> object_idxs",
                                "object_idxs.emplace_back(", "const std::vector<size_t> object_idx(")):
            continue
        if re.fullmatch(r'const auto \w+ = wxString::Format\(L".*"\);', stripped):
            continue
        if stripped.startswith("new_project(false, false,"):
            line = "    new_project();\n"
        lines.append(line)
    text = "".join(lines)
    text = text.replace("void adjust_settings_for_flowrate_calib(", "void Plater::adjust_settings_for_flowrate_calib(")
    text = text.replace("wxGetApp().preset_bundle->", "m_presets.")
    text = text.replace("wxGetApp().preset_bundle", "&m_presets")
    text = text.replace("p->background_process.fff_print()->", "m_print.")
    text = text.replace("p->model", "m_model")
    text = text.replace('sidebar().obj_list()->load_generic_subobject("Cube", ModelVolumeType::INVALID)', "load_generic_subobject()")
    text = text.replace("_L(", "std::string(")
    text = text.replace("get_notification_manager()->push_notification(msg.ToStdString())", "m_notifications.push_back(msg)")
    text = text.replace("}, transformation_type)", "})")
    text = text.replace('    canvas->do_scale("");', "    for (auto* object : objects)\n        object->ensure_on_bed();")
    text = re.sub(r'    wxCHECK_RET\((.*), (".*")\);',
                  r'    if (!(\1))\n        throw std::out_of_range(\2);', text)
    assert "wxGetApp" not in text and "wxString" not in text and "wxCHECK" not in text
    return text


adapted = (source_dir / "PlaterCalibration.inc").read_text(encoding="utf-8")
adapted = normalized_body(adapted[adapted.index(origin["start"]):])

def adapt_flow_target(text):
    # Intentional SDK extension, separate from the GUI-only adaptation above.
    # Keep the original formulas, resources and all other calibration entries.
    start = text.index("// Adjust settings for flowrate calibration")
    end = text.index("void Plater::calib_temp(", start)
    section = text[start:end]
    replacements = {
        "float nozzle_diameter = nozzle_diameter_config->values[0];":
            "float nozzle_diameter = m_flow_target.nozzle_diameter;",
        'auto cur_flowrate = filament_config->option<ConfigOptionFloats>("filament_flow_ratio")->get_at(0);':
            "auto cur_flowrate = m_flow_target.baseline_flow_ratio;",
        'double filament_max_volumetric_speed = filament_config->option<ConfigOptionFloats>("filament_max_volumetric_speed")->get_at(0);':
            "double filament_max_volumetric_speed = m_flow_target.max_volumetric_speed;",
        "    // ORCA: pass the pattern\n": "    bind_flow_model();\n    // ORCA: pass the pattern\n",
    }
    for old, new in replacements.items():
        assert section.count(old) == 1, f"Flow target adaptation anchor changed: {old}"
        section = section.replace(old, new)
    # Preserve the flow formulas while selecting their speed from the nozzle column.
    old_reads = """    double internal_solid_speed = std::floor(std::min(print_config->opt_float("internal_solid_infill_speed"), max_infill_speed));
    double top_surface_speed = std::floor(std::min(print_config->opt_float("top_surface_speed"), max_infill_speed));"""
    new_reads = """    const auto process_config = m_presets.full_config(false);
    const auto read_infill_speed = [&](const char* key) {
        const auto* speeds = dynamic_cast<const ConfigOptionVector<double>*>(print_config->option(key));
        if (!speeds || speeds->type() != coFloats || speeds->empty())
            throw std::invalid_argument(std::string("Flow calibration requires a process speed for ") + key);

        const auto nozzle = m_flow_target.logical_extruder;
        std::size_t column = nozzle;
        if (speeds->size() > 1) {
            // Process columns use logical nozzle IDs. The physical tool mapping is for machine commands.
            const auto* types = process_config.option<ConfigOptionEnumsGeneric>("extruder_type");
            const auto* volumes = process_config.option<ConfigOptionEnumsGeneric>("nozzle_volume_type");
            if (!types || types->empty() || !volumes || volumes->empty())
                throw std::invalid_argument("Flow calibration cannot resolve the selected nozzle variant");
            const auto type = ExtruderType(types->get_at(nozzle));
            auto volume = NozzleVolumeType(volumes->get_at(nozzle));
            const auto* material_volumes = process_config.option<ConfigOptionInts>("filament_volume_map");
            const auto* filaments = process_config.option<ConfigOptionInts>("filament_map");
            const auto nozzle_count = int(nozzle_diameter_config->size());
            std::vector<std::vector<NozzleVolumeType>> nozzle_volumes;
            if ((volume == nvtHybrid || process_config.get_extruder_nozzle_volume_count(nozzle_count, nozzle_volumes) > nozzle_count) &&
                material_volumes && filaments && material_volumes->size() == filaments->size() && m_flow_target.slot < material_volumes->size())
                volume = NozzleVolumeType(material_volumes->values[m_flow_target.slot]);
            int index = process_config.get_index_for_extruder(int(nozzle + 1), "print_extruder_id", type, volume, "print_extruder_variant");
            if (index < 0) {
                const auto* variants = process_config.option<ConfigOptionStrings>("print_extruder_variant");
                const auto* ids = process_config.option<ConfigOptionInts>("print_extruder_id");
                if (variants && ids && !ids->empty() && variants->size() == ids->size())
                    index = find_variant_index(get_extruder_variant_string(type, volume), int(nozzle + 1), variants->values, ids->values);
            }
            if (index < 0 || std::size_t(index) >= speeds->size())
                throw std::invalid_argument(std::string("Flow calibration has no selected nozzle speed for ") + key);
            column = std::size_t(index);
        }
        // The native accessor broadcasts a legacy single value to every nozzle.
        const double speed = speeds->get_at(column);
        if (!std::isfinite(speed))
            throw std::invalid_argument(std::string("Flow calibration has an unset or invalid process speed for ") + key);
        return speed;
    };
    double internal_solid_speed = std::floor(std::min(read_infill_speed("internal_solid_infill_speed"), max_infill_speed));
    double top_surface_speed = std::floor(std::min(read_infill_speed("top_surface_speed"), max_infill_speed));"""
    assert section.count(old_reads) == 1, "Unexpected flow speed adaptation anchor"
    section = section.replace(old_reads, new_reads)
    return text[:start] + section + text[end:]

def adapt_v253_options(text):
    # v2.5.3 stores these process values per nozzle. Preserve the old fallback
    # logic and values while matching the already-reviewed SDK call sites.
    reads = {
        "outer_wall_acceleration": 1, "inner_wall_acceleration": 1, "default_acceleration": 1,
        "default_jerk": 2, "outer_wall_jerk": 1, "inner_wall_jerk": 1,
    }
    for option, count in reads.items():
        old = f'print_config.option<ConfigOptionFloat>("{option}")->value'
        assert text.count(old) == count, f"Unexpected v2.5.3 option read: {option}"
        text = text.replace(old, f'print_config.get_abs_value_at("{option}", params.extruder_id)')

    writes = {
        "outer_wall_speed": 7, "outer_wall_acceleration": 5, "default_jerk": 4,
        "default_junction_deviation": 4, "default_acceleration": 3,
        "outer_wall_jerk": 1, "inner_wall_jerk": 1, "top_surface_jerk": 1,
        "infill_jerk": 1, "travel_jerk": 1, "inner_wall_speed": 1,
        "top_solid_infill_flow_ratio": 1, "internal_solid_infill_speed": 1, "top_surface_speed": 1,
    }
    for option, count in writes.items():
        pattern = rf'(set_key_value\( *"{option}", new )ConfigOptionFloat\(([^\n]+)\)(\);)'
        text, matched = re.subn(pattern, r'\1ConfigOptionFloatsNullable{\2}\3', text)
        assert matched == count, f"Unexpected v2.5.3 option write: {option}"

    old = """    for (const auto& opt : SuggestedConfigCalibPAPattern().float_pairs) {
        print_config.set_key_value(
            opt.first,
            new ConfigOptionFloat(opt.second)
        );
    }"""
    assert text.count(old) == 1, "Unexpected v2.5.3 PA pattern options"
    new = old.replace(".float_pairs", ".floats_pairs").replace("ConfigOptionFloat(", "ConfigOptionFloatsNullable(")
    return text.replace(old, new)


assert adapted == adapt_v253_options(adapt_flow_target(adapt_gui_access(body))), (
    "Calibration changes exceed the explicit GUI, flow-target and v2.5.3 option adaptations"
)
print("Verified Plater reference", origin["revision"], "and calibration kernels", origin["algorithm_revision"])
