#include "libslic3r/Model.hpp"
#include "libslic3r/Print.hpp"
#include "libslic3r/PrintConfig.hpp"
#include "libslic3r/TriangleMesh.hpp"
#include "libslic3r/Utils.hpp"

#include <exception>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

int main(int argc, char **argv)
{
    try {
        if (argc != 3)
            throw std::runtime_error("Expected resource directory and output G-code path");
        Slic3r::set_resources_dir(argv[1]);
        Slic3r::DynamicPrintConfig config = Slic3r::DynamicPrintConfig::full_print_config();
        config.set_deserialize_strict({
            {"gcode_flavor", "marlin"}, {"layer_height", "0.2"},
            {"initial_layer_print_height", "0.2"}, {"nozzle_diameter", "0.4"},
            {"filament_diameter", "1.75"}, {"skirt_loops", "0"},
            {"brim_type", "no_brim"}, {"enable_support", "0"},
            {"use_relative_e_distances", "1"}, {"before_layer_change_gcode", "G92 E0"},
            {"gcode_comments", "1"}, {"machine_start_gcode", ""}, {"machine_end_gcode", ""}
        });
        Slic3r::Model model;
        auto *object = model.add_object("headless_cube", "", Slic3r::make_cube(10.0, 10.0, 2.0));
        object->add_instance();
        object->ensure_on_bed();
        Slic3r::Print print;
        print.set_status_silent();
        print.auto_assign_extruders(object);
        print.apply(model, config);
        const auto error = print.validate();
        if (!error.string.empty())
            throw std::runtime_error(error.string);
        print.process();
        print.export_gcode(argv[2], nullptr);
        std::ifstream input(argv[2], std::ios::binary);
        const std::string gcode((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        if (gcode.find("G1 ") == std::string::npos || gcode.find(" E") == std::string::npos)
            throw std::runtime_error("G-code contains no extrusion moves");
        std::cout << "resources=" << Slic3r::resources_dir() << "\noutput=" << argv[2]
                  << "\nbytes=" << gcode.size() << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
