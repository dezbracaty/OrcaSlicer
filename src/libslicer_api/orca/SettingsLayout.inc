// Ordered pages and sections from OrcaSlicer v2.4.1 src/slic3r/GUI/Tab.cpp.
// Project inputs and continuous-fiber fields also have explicit placements.
    {SettingGroup::Process, "quality", "Quality", {
        {"layer-height", "Layer height", {
            "layer_height", "initial_layer_print_height",
        }},
        {"line-width", "Line width", {
            "line_width", "initial_layer_line_width", "outer_wall_line_width", "inner_wall_line_width",
            "top_surface_line_width", "sparse_infill_line_width", "internal_solid_infill_line_width",
            "support_line_width", "bridge_line_width",
        }},
        {"seam", "Seam", {
            "seam_position", "staggered_inner_seams", "seam_gap", "seam_slope_type", "seam_slope_conditional",
            "scarf_angle_threshold", "scarf_overhang_threshold", "scarf_joint_speed", "seam_slope_start_height",
            "seam_slope_entire_loop", "seam_slope_min_length", "seam_slope_steps", "scarf_joint_flow_ratio",
            "seam_slope_inner_walls", "role_based_wipe_speed", "wipe_speed", "wipe_on_loops",
            "wipe_before_external_loop",
        }},
        {"precision", "Precision", {
            "slice_closing_radius", "resolution", "enable_arc_fitting", "xy_hole_compensation",
            "xy_contour_compensation", "elefant_foot_compensation", "elefant_foot_layers_density",
            "elefant_foot_compensation_layers", "precise_outer_wall", "precise_z_height", "hole_to_polyhole",
            "hole_to_polyhole_threshold", "hole_to_polyhole_twisted",
        }},
        {"ironing", "Ironing", {
            "ironing_type", "ironing_pattern", "ironing_flow", "ironing_spacing", "ironing_inset",
            "ironing_angle", "ironing_angle_fixed",
        }},
        {"z-contouring", "Z contouring", {
            "zaa_enabled", "zaa_minimize_perimeter_height", "zaa_min_z", "zaa_dont_alternate_fill_direction",
        }},
        {"wall-generator", "Wall generator", {
            "wall_generator", "wall_transition_angle", "wall_transition_filter_deviation",
            "wall_transition_length", "wall_distribution_count", "initial_layer_min_bead_width",
            "min_bead_width", "min_feature_size", "min_length_factor", "wall_maximum_resolution",
            "wall_maximum_deviation",
        }},
        {"walls-and-surfaces", "Walls and surfaces", {
            "wall_sequence", "is_infill_first", "wall_direction", "print_flow_ratio",
            "top_solid_infill_flow_ratio", "bottom_solid_infill_flow_ratio", "set_other_flow_ratios",
            "first_layer_flow_ratio", "outer_wall_flow_ratio", "inner_wall_flow_ratio", "overhang_flow_ratio",
            "sparse_infill_flow_ratio", "internal_solid_infill_flow_ratio", "gap_fill_flow_ratio",
            "support_flow_ratio", "support_interface_flow_ratio", "only_one_wall_first_layer",
            "only_one_wall_top", "min_width_top_surface", "reduce_crossing_wall", "max_travel_detour_distance",
            "small_area_infill_flow_compensation", "small_area_infill_flow_compensation_model",
        }},
        {"bridging", "Bridging", {
            "bridge_flow", "internal_bridge_flow", "bridge_density", "internal_bridge_density", "thick_bridges",
            "thick_internal_bridges", "enable_extra_bridge_layer", "dont_filter_internal_bridges",
            "counterbore_hole_bridging",
        }},
        {"overhangs", "Overhangs", {
            "detect_overhang_wall", "make_overhang_printable", "make_overhang_printable_angle",
            "make_overhang_printable_hole_size", "extra_perimeters_on_overhangs", "overhang_reverse",
            "overhang_reverse_internal_only", "overhang_reverse_threshold",
        }},
    }},
    {SettingGroup::Process, "strength", "Strength", {
        {"walls", "Walls", {
            "wall_loops", "alternate_extra_wall", "detect_thin_wall",
        }},
        {"top-bottom-shells", "Top/bottom shells", {
            "top_shell_layers", "top_shell_thickness", "top_surface_density", "top_surface_pattern",
            "bottom_shell_layers", "bottom_shell_thickness", "bottom_surface_density", "bottom_surface_pattern",
            "top_bottom_infill_wall_overlap",
        }},
        {"infill", "Infill", {
            "sparse_infill_density", "fill_multiline", "sparse_infill_pattern", "gyroid_optimized",
            "infill_direction", "sparse_infill_rotate_template", "skin_infill_density",
            "skeleton_infill_density", "infill_lock_depth", "skin_infill_depth", "skin_infill_line_width",
            "skeleton_infill_line_width", "symmetric_infill_y_axis", "infill_shift_step",
            "lateral_lattice_angle_1", "lateral_lattice_angle_2", "infill_overhang_angle",
            "lightning_overhang_angle", "lightning_prune_angle", "lightning_straightening_angle",
            "infill_anchor_max", "infill_anchor", "internal_solid_infill_pattern", "solid_infill_direction",
            "solid_infill_rotate_template", "gap_fill_target", "filter_out_gap_fill", "infill_wall_overlap",
        }},
        {"advanced", "Advanced", {
            "align_infill_direction_to_model", "extra_solid_infills", "bridge_angle", "internal_bridge_angle",
            "relative_bridge_angle", "minimum_sparse_infill_area", "infill_combination",
            "infill_combination_max_layer_height", "detect_narrow_internal_solid_infill",
            "ensure_vertical_shell_thickness",
        }},
    }},
    {SettingGroup::Process, "speed", "Speed", {
        {"first-layer-speed", "First layer speed", {
            "initial_layer_speed", "initial_layer_infill_speed", "initial_layer_travel_speed",
            "slow_down_layers",
        }},
        {"other-layers-speed", "Other layers speed", {
            "outer_wall_speed", "inner_wall_speed", "small_perimeter_speed", "small_perimeter_threshold",
            "sparse_infill_speed", "internal_solid_infill_speed", "top_surface_speed", "gap_infill_speed",
            "ironing_speed", "support_speed", "support_interface_speed",
        }},
        {"overhang-speed", "Overhang speed", {
            "enable_overhang_speed", "slowdown_for_curled_perimeters", "overhang_1_4_speed",
            "overhang_2_4_speed", "overhang_3_4_speed", "overhang_4_4_speed", "bridge_speed",
            "internal_bridge_speed",
        }},
        {"travel-speed", "Travel speed", {
            "travel_speed",
        }},
        {"acceleration", "Acceleration", {
            "default_acceleration", "outer_wall_acceleration", "inner_wall_acceleration", "bridge_acceleration",
            "sparse_infill_acceleration", "internal_solid_infill_acceleration", "initial_layer_acceleration",
            "initial_layer_travel_acceleration", "top_surface_acceleration", "travel_acceleration",
            "accel_to_decel_enable", "accel_to_decel_factor",
        }},
        {"junction-deviation", "Junction Deviation", {
            "default_junction_deviation",
        }},
        {"jerk-xy", "Jerk(XY)", {
            "default_jerk", "outer_wall_jerk", "inner_wall_jerk", "infill_jerk", "top_surface_jerk",
            "initial_layer_jerk", "initial_layer_travel_jerk", "travel_jerk",
        }},
        {"advanced", "Advanced", {
            "max_volumetric_extrusion_rate_slope", "max_volumetric_extrusion_rate_slope_segment_length",
            "extrusion_rate_smoothing_external_perimeter_only",
        }},
    }},
    {SettingGroup::Process, "support", "Support", {
        {"support", "Support", {
            "enable_support", "support_type", "support_style", "support_threshold_angle",
            "support_threshold_overlap", "raft_first_layer_density", "raft_first_layer_expansion",
            "support_on_build_plate_only", "support_critical_regions_only", "support_remove_small_overhang",
        }},
        {"raft", "Raft", {
            "raft_layers", "raft_contact_distance",
        }},
        {"support-filament", "Support filament", {
            "support_filament", "support_interface_filament", "support_interface_not_for_body",
        }},
        {"support-ironing", "Support ironing", {
            "support_ironing", "support_ironing_pattern", "support_ironing_flow", "support_ironing_spacing",
        }},
        {"advanced", "Advanced", {
            "support_top_z_distance", "support_bottom_z_distance", "tree_support_wall_count",
            "support_base_pattern", "support_base_pattern_spacing", "support_angle",
            "support_interface_top_layers", "support_interface_bottom_layers", "support_interface_pattern",
            "support_interface_spacing", "support_bottom_interface_spacing", "support_expansion",
            "support_object_xy_distance", "support_object_first_layer_gap", "bridge_no_support",
            "max_bridge_length", "independent_support_layer_height",
        }},
        {"tree-supports", "Tree supports", {
            "tree_support_tip_diameter", "tree_support_branch_distance", "tree_support_branch_distance_organic",
            "tree_support_top_rate", "tree_support_branch_diameter", "tree_support_branch_diameter_organic",
            "tree_support_branch_diameter_angle", "tree_support_branch_angle",
            "tree_support_branch_angle_organic", "tree_support_angle_slow", "tree_support_auto_brim",
            "tree_support_brim_width",
        }},
    }},
    {SettingGroup::Process, "multimaterial", "Multimaterial", {
        {"prime-tower", "Prime tower", {
            "enable_prime_tower", "prime_tower_skip_points", "enable_tower_interface_features",
            "enable_tower_interface_cooldown_during_tower", "prime_tower_enable_framework", "prime_tower_width",
            "prime_volume", "prime_tower_brim_width", "prime_tower_infill_gap", "wipe_tower_rotation_angle",
            "wipe_tower_bridging", "wipe_tower_extra_spacing", "wipe_tower_extra_flow",
            "wipe_tower_max_purge_speed", "wipe_tower_wall_type", "wipe_tower_cone_angle",
            "wipe_tower_extra_rib_length", "wipe_tower_rib_width", "wipe_tower_fillet_wall",
            "wipe_tower_no_sparse_layers", "single_extruder_multi_material_priming", "wipe_tower_x",
            "wipe_tower_y", "wipe_tower_position_mode",
        }},
        {"filament-for-features", "Filament for Features", {
            "outer_wall_filament_id", "inner_wall_filament_id", "sparse_infill_filament_id",
            "internal_solid_filament_id", "top_surface_filament_id", "bottom_surface_filament_id",
            "wipe_tower_filament",
        }},
        {"ooze-prevention", "Ooze prevention", {
            "ooze_prevention", "standby_temperature_delta", "preheat_time", "preheat_steps",
        }},
        {"flush-options", "Flush options", {
            "flush_into_infill", "flush_into_objects", "flush_into_support",
        }},
        {"advanced", "Advanced", {
            "interlocking_beam", "interface_shells", "mmu_segmented_region_max_width",
            "mmu_segmented_region_interlocking_depth", "interlocking_beam_width", "interlocking_orientation",
            "interlocking_beam_layer_count", "interlocking_depth", "interlocking_boundary_avoidance",
        }},
    }},
    {SettingGroup::Process, "others", "Others", {
        {"skirt", "Skirt", {
            "skirt_loops", "skirt_type", "min_skirt_length", "skirt_distance", "skirt_start_angle",
            "skirt_speed", "skirt_height", "draft_shield", "single_loop_draft_shield",
        }},
        {"brim", "Brim", {
            "brim_type", "brim_width", "brim_object_gap", "brim_flow_ratio", "brim_use_efc_outline",
            "combine_brims", "brim_ears_max_angle", "brim_ears_detection_length",
        }},
        {"special-mode", "Special mode", {
            "slicing_mode", "print_sequence", "print_order", "spiral_mode", "spiral_mode_smooth",
            "spiral_mode_max_xy_smoothing", "spiral_starting_flow_ratio", "spiral_finishing_flow_ratio",
            "timelapse_type", "enable_wrapping_detection", "curr_bed_type",
        }},
        {"fuzzy-skin", "Fuzzy Skin", {
            "fuzzy_skin", "fuzzy_skin_mode", "fuzzy_skin_noise_type", "fuzzy_skin_point_distance",
            "fuzzy_skin_thickness", "fuzzy_skin_scale", "fuzzy_skin_octaves", "fuzzy_skin_persistence",
            "fuzzy_skin_ripples_per_layer", "fuzzy_skin_ripple_offset",
            "fuzzy_skin_layers_between_ripple_offset", "fuzzy_skin_first_layer",
        }},
        {"g-code-output", "G-code output", {
            "reduce_infill_retraction", "gcode_add_line_number", "gcode_comments", "gcode_label_objects",
            "exclude_object", "filename_format",
        }},
        {"change-extrusion-role-g-code", "Change extrusion role G-code", {
            "process_change_extrusion_role_gcode",
        }},
        {"post-processing-scripts", "Post-processing Scripts", {
            "post_process",
        }},
        {"notes", "Notes", {
            "notes",
        }},
    }},
    {SettingGroup::Process, "continuous-fiber", "Continuous fiber", {
        {"reinforced-contours", "Reinforced contours", {
            "generate_reinforced_perimeters", "fiber_contour_include_holes",
            "fiber_contour_allow_partial_holes", "outer_reinforced_perimeters_counts",
            "reinforced_perimeters_filament", "fiber_width", "fiber_contour_layer_interval",
            "fiber_contour_bend_radius",
            "fiber_contour_boundary_clearance", "fiber_contour_infill_clearance", "fiber_contour_max_speed",
            "fiber_contour_acceleration", "fiber_contour_feed_ratio", "fiber_contour_min_speed",
        }},
        {"reinforced-infill", "Reinforced infill", {
            "generate_reinforced_infills", "reinforced_infill_density", "reinforced_infill_pattern",
            "fiber_infill_angle_sequence", "reinforced_infill_filament", "fiber_infill_layer_interval",
            "fiber_infill_bend_radius", "fiber_infill_turn_feed_multiplier",
            "fiber_infill_max_speed", "fiber_infill_acceleration",
            "fiber_infill_feed_ratio", "fiber_infill_min_speed",
        }},
        {"fiber-routing", "Fiber routing", {
            "fiber_connect_adjacent_rings",
            "fiber_connection_tail_trim_widths", "fiber_connection_head_trim_widths",
            "fiber_fill_debug", "fiber_minimum_path_length", "fiber_corner_stabilization_length",
            "fiber_concentric_corner_stabilization_length", "fiber_resin_overlap",
            "fiber_toolchange_approach_speed", "fiber_prefeed_extra_length",
            "fiber_prefeed_speed", "fiber_z_hop_height", "fiber_landing_length", "fiber_landing_speed",
            "fiber_adhesion_dwell_ms", "fiber_start_speed", "fiber_start_stabilization_length",
            "fiber_minimum_effective_length", "fiber_finish_extension_length", "fiber_outside_tolerance",
            "fiber_corner_transition_length", "fiber_speed_sampling_length", "fiber_tail_min_speed",
            "fiber_tail_max_speed", "fiber_tail_speed_step_length", "fiber_finish_overlap_length",
            "fiber_finish_motion_speed",
        }},
        {"resin-infill", "Continuous fiber resin infill", {
            "fiber_resin_fill_pattern", "fiber_resin_fill_density", "fiber_resin_fill_direction",
            "fiber_resin_fill_rotate_template", "fiber_resin_fill_align_to_model", "fiber_resin_fill_line_width",
            "fiber_resin_fill_multiline", "fiber_resin_fill_anchor", "fiber_resin_fill_anchor_max",
            "fiber_resin_fill_speed", "fiber_resin_fill_acceleration",
        }},
    }},
    {SettingGroup::Filament, "filament", "Filament", {
        {"basic-information", "Basic information", {
            "filament_type", "filament_vendor", "filament_soluble", "filament_is_support",
            "filament_change_length", "default_filament_colour", "filament_diameter",
            "filament_adhesiveness_category", "filament_density", "filament_shrink",
            "filament_shrinkage_compensation_z", "filament_cost", "temperature_vitrification",
            "idle_temperature", "nozzle_temperature_range_low", "nozzle_temperature_range_high",
            "filament_colour",
            "filament_process_type",
        }},
        {"flow-ratio-and-pressure-advance", "Flow ratio and Pressure Advance", {
            "pellet_flow_coefficient", "filament_flow_ratio", "enable_pressure_advance", "pressure_advance",
            "adaptive_pressure_advance", "adaptive_pressure_advance_overhangs",
            "adaptive_pressure_advance_bridges", "adaptive_pressure_advance_model",
            "filament_fiber_feed_correction",
        }},
        {"print-chamber-temperature", "Print chamber temperature", {
            "activate_chamber_temp_control", "chamber_temperature", "chamber_minimal_temperature",
        }},
        {"print-temperature", "Print temperature", {
            "nozzle_temperature_initial_layer", "nozzle_temperature",
        }},
        {"bed-temperature", "Bed temperature", {
            "supertack_plate_temp_initial_layer", "supertack_plate_temp", "cool_plate_temp_initial_layer",
            "cool_plate_temp", "textured_cool_plate_temp_initial_layer", "textured_cool_plate_temp",
            "eng_plate_temp_initial_layer", "eng_plate_temp", "hot_plate_temp_initial_layer", "hot_plate_temp",
            "textured_plate_temp_initial_layer", "textured_plate_temp",
        }},
        {"volumetric-speed-limitation", "Volumetric speed limitation", {
            "filament_adaptive_volumetric_speed", "filament_max_volumetric_speed",
        }},
    }},
    {SettingGroup::Filament, "cooling", "Cooling", {
        {"cooling-for-specific-layer", "Cooling for specific layer", {
            "close_fan_the_first_x_layers", "full_fan_speed_layer",
        }},
        {"part-cooling-fan", "Part cooling fan", {
            "fan_min_speed", "fan_cooling_layer_time", "fan_max_speed", "slow_down_layer_time",
            "reduce_fan_stop_start_freq", "slow_down_for_layer_cooling", "dont_slow_down_outer_wall",
            "slow_down_min_speed", "enable_overhang_bridge_fan", "overhang_fan_threshold", "overhang_fan_speed",
            "internal_bridge_fan_speed", "support_material_interface_fan_speed", "ironing_fan_speed",
        }},
        {"auxiliary-part-cooling-fan", "Auxiliary part cooling fan", {
            "additional_cooling_fan_speed",
        }},
        {"exhaust-fan", "Exhaust fan", {
            "activate_air_filtration", "activate_air_filtration_during_print", "during_print_exhaust_fan_speed",
            "activate_air_filtration_on_completion", "complete_print_exhaust_fan_speed",
        }},
    }},
    {SettingGroup::Filament, "setting-overrides", "Setting Overrides", {
        {"retraction", "Retraction", {
            "filament_retraction_length", "filament_z_hop", "filament_z_hop_types",
            "filament_retract_lift_above", "filament_retract_lift_below", "filament_retract_lift_enforce",
            "filament_retraction_speed", "filament_deretraction_speed", "filament_retract_restart_extra",
            "filament_retraction_minimum_travel", "filament_retract_when_changing_layer", "filament_wipe",
            "filament_wipe_distance", "filament_retract_before_wipe", "filament_long_retractions_when_cut",
            "filament_retraction_distances_when_cut",
        }},
        {"ironing", "Ironing", {
            "filament_ironing_flow", "filament_ironing_spacing", "filament_ironing_inset",
            "filament_ironing_speed",
        }},
    }},
    {SettingGroup::Filament, "advanced", "Advanced", {
        {"filament-start-g-code", "Filament start G-code", {
            "filament_start_gcode",
        }},
        {"change-extrusion-role-g-code", "Change extrusion role G-code", {
            "filament_change_extrusion_role_gcode",
        }},
        {"filament-end-g-code", "Filament end G-code", {
            "filament_end_gcode",
        }},
    }},
    {SettingGroup::Filament, "multimaterial", "Multimaterial", {
        {"wipe-tower-parameters", "Wipe tower parameters", {
            "filament_minimal_purge_on_wipe_tower", "filament_tower_interface_pre_extrusion_dist",
            "filament_tower_interface_pre_extrusion_length", "filament_tower_ironing_area",
            "filament_tower_interface_purge_volume", "filament_tower_interface_print_temp",
            "filament_exclude_from_wipe_tower",
        }},
        {"multi-filament", "Multi Filament", {
            "long_retractions_when_ec", "retraction_distances_when_ec",
        }},
        {"tool-change-parameters-with-single-extruder-mm-printers", "Tool change parameters with single extruder MM printers", {
            "filament_loading_speed_start", "filament_loading_speed", "filament_unloading_speed_start",
            "filament_unloading_speed", "filament_toolchange_delay", "filament_cooling_moves",
            "filament_cooling_initial_speed", "filament_cooling_final_speed", "filament_stamping_loading_speed",
            "filament_stamping_distance",
            "filament_ramming_parameters",
        }},
        {"tool-change-parameters-with-multi-extruder-mm-printers", "Tool change parameters with multi extruder MM printers", {
            "filament_multitool_ramming", "filament_multitool_ramming_volume",
            "filament_multitool_ramming_flow",
        }},
    }},
    {SettingGroup::Filament, "dependencies", "Dependencies", {
        {"compatible-printers", "Compatible printers", {
            "compatible_printers_condition",
        }},
        {"compatible-process-profiles", "Compatible process profiles", {
            "compatible_prints_condition",
        }},
    }},
    {SettingGroup::Filament, "notes", "Notes", {
        {"notes", "Notes", {
            "filament_notes",
        }},
    }},
    {SettingGroup::Printer, "basic-information", "Basic information", {
        {"printable-space", "Printable space", {
            "printable_area", "parallel_printheads_count", "bed_exclude_area", "printable_height",
            "support_multi_bed_types", "best_object_pos", "z_offset", "preferred_orientation",
            "parallel_printheads_bed_exclude_areas",
        }},
        {"advanced", "Advanced", {
            "printer_structure", "gcode_flavor", "pellet_modded_printer", "bbl_use_printhost", "use_3mf",
            "scan_first_layer", "enable_power_loss_recovery", "disable_m73", "thumbnails",
            "use_relative_e_distances", "use_firmware_retraction", "time_cost",
        }},
        {"cooling-fan", "Cooling Fan", {
            "fan_speedup_time", "fan_speedup_overhangs", "fan_kickstart", "part_cooling_fan_min_pwm",
        }},
        {"extruder-clearance", "Extruder Clearance", {
            "extruder_clearance_radius", "extruder_clearance_height_to_rod", "extruder_clearance_height_to_lid",
        }},
        {"adaptive-bed-mesh", "Adaptive bed mesh", {
            "bed_mesh_min", "bed_mesh_max", "bed_mesh_probe_distance", "adaptive_bed_mesh_margin",
        }},
        {"accessory", "Accessory", {
            "nozzle_type", "nozzle_hrc", "auxiliary_fan", "support_chamber_temp_control",
            "support_air_filtration",
        }},
    }},
    {SettingGroup::Printer, "machine-g-code", "Machine G-code", {
        {"file-header-g-code", "File header G-code", {
            "file_start_gcode",
        }},
        {"machine-start-g-code", "Machine start G-code", {
            "machine_start_gcode",
        }},
        {"machine-end-g-code", "Machine end G-code", {
            "machine_end_gcode",
        }},
        {"printing-by-object-g-code", "Printing by object G-code", {
            "printing_by_object_gcode",
        }},
        {"before-layer-change-g-code", "Before layer change G-code", {
            "before_layer_change_gcode",
        }},
        {"layer-change-g-code", "Layer change G-code", {
            "layer_change_gcode",
        }},
        {"timelapse-g-code", "Timelapse G-code", {
            "time_lapse_gcode",
        }},
        {"clumping-detection-g-code", "Clumping Detection G-code", {
            "wrapping_detection_gcode",
        }},
        {"change-filament-g-code", "Change filament G-code", {
            "change_filament_gcode",
        }},
        {"change-extrusion-role-g-code", "Change extrusion role G-code", {
            "change_extrusion_role_gcode",
        }},
        {"pause-g-code", "Pause G-code", {
            "machine_pause_gcode",
        }},
        {"template-custom-g-code", "Template Custom G-code", {
            "template_custom_gcode",
        }},
    }},
    {SettingGroup::Printer, "motion-ability", "Motion ability", {
        {"advanced", "Advanced", {
            "emit_machine_limits_to_gcode",
        }},
        {"resonance-compensation", "Resonance Compensation", {
            "resonance_avoidance", "min_resonance_avoidance_speed", "max_resonance_avoidance_speed",
            "input_shaping_emit", "input_shaping_type", "input_shaping_freq_x", "input_shaping_freq_y",
            "input_shaping_damp_x", "input_shaping_damp_y",
        }},
        {"speed-limitation", "Speed limitation", {
            "machine_max_speed_x", "machine_max_speed_y", "machine_max_speed_z", "machine_max_speed_e",
        }},
        {"acceleration-limitation", "Acceleration limitation", {
            "machine_max_acceleration_x", "machine_max_acceleration_y", "machine_max_acceleration_z",
            "machine_max_acceleration_e", "machine_max_acceleration_extruding",
            "machine_max_acceleration_retracting", "machine_max_acceleration_travel",
        }},
        {"jerk-limitation", "Jerk limitation", {
            "machine_max_junction_deviation", "machine_max_jerk_x", "machine_max_jerk_y", "machine_max_jerk_z",
            "machine_max_jerk_e",
        }},
    }},
    {SettingGroup::Printer, "extruder", "Extruder", {
        {"basic-information", "Basic information", {
            "nozzle_diameter", "nozzle_volume", "extruder_printable_height", "extruder_printable_area",
            "toolhead_process_capabilities", "physical_tool_sides",
        }},
        {"layer-height-limits", "Layer height limits", {
            "min_layer_height", "max_layer_height",
        }},
        {"position", "Position", {
            "extruder_offset",
        }},
        {"retraction", "Retraction", {
            "retraction_length", "retract_restart_extra", "retraction_speed", "deretraction_speed",
            "retraction_minimum_travel", "retract_when_changing_layer", "wipe", "wipe_distance",
            "retract_before_wipe",
        }},
        {"z-hop", "Z-Hop", {
            "retract_lift_enforce", "z_hop_types", "z_hop", "travel_slope", "retract_lift_above",
            "retract_lift_below",
        }},
        {"retraction-when-switching-material", "Retraction when switching material", {
            "retract_length_toolchange", "retract_restart_extra_toolchange", "long_retractions_when_cut",
            "retraction_distances_when_cut",
        }},
    }},
    {SettingGroup::Printer, "multimaterial", "Multimaterial", {
        {"single-extruder-multi-material-setup", "Single extruder multi-material setup", {
            "single_extruder_multi_material", "manual_filament_change", "bed_temperature_formula",
            "physical_extruder_map",
        }},
        {"wipe-tower", "Wipe tower", {
            "wipe_tower_type", "purge_in_prime_tower", "enable_filament_ramming", "tool_change_on_wipe_tower",
        }},
        {"single-extruder-multi-material-parameters", "Single extruder multi-material parameters", {
            "cooling_tube_retraction", "cooling_tube_length", "parking_pos_retraction", "extra_loading_move",
            "high_current_on_filament_swap",
        }},
        {"advanced", "Advanced", {
            "machine_load_filament_time", "machine_unload_filament_time", "machine_tool_change_time",
        }},
    }},
    {SettingGroup::Printer, "continuous-fiber", "Continuous fiber", {
        {"fiber-tool", "Fiber tool", {
            "fiber_cut_to_contact_length", "fiber_cut_gcode", "toolhead_fiber_e_units_per_mm",
            "toolhead_fiber_protocol_id",
        }},
    }},
    {SettingGroup::Printer, "notes", "Notes", {
        {"notes", "Notes", {
            "printer_notes",
        }},
    }},
