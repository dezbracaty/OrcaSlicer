// Hackish wrapper around the ClipperLib library to compile the Clipper library using Slic3r::Point.

#include "clipper.hpp"

// Don't include <clipper/clipper.hpp> for the second time.
#define clipper_hpp

// Override ClipperLib namespace to Slic3r::ClipperLib
#define CLIPPERLIB_NAMESPACE_PREFIX	Slic3r
// Override Slic3r::ClipperLib::IntPoint to Slic3r::Point
#define CLIPPERLIB_INTPOINT_TYPE    Slic3r::Point

#include <clipper/clipper.cpp>

namespace Slic3r {
namespace {
void append_fiber_offset_polygon(ClipperLib::PolyNode& polygon, ExPolygons& result)
{
    const size_t index = result.size();
    result.emplace_back();
    result[index].contour.points = std::move(polygon.Contour);
    for (auto* hole : polygon.Childs) {
        result[index].holes.emplace_back(std::move(hole->Contour));
        for (auto* island : hole->Childs)
            append_fiber_offset_polygon(*island, result);
    }
}

} // namespace

ExPolygons clipper6_union_to_expolygons(const ClipperLib::Paths& paths)
{
    ClipperLib::Clipper clipper;
    clipper.AddPaths(paths, ClipperLib::ptSubject, true);
    ClipperLib::PolyTree tree;
    clipper.Execute(ClipperLib::ctUnion, tree, ClipperLib::pftNonZero, ClipperLib::pftNonZero);
    ExPolygons result;
    for (auto* polygon : tree.Childs)
        append_fiber_offset_polygon(*polygon, result);
    return result;
}

double clipper6_outside_length(const Polyline& line, const ExPolygons& area)
{
    ClipperLib::Clipper clipper;
    clipper.AddPath(line.points, ClipperLib::ptSubject, false);
    for (const ExPolygon& region : area) {
        clipper.AddPath(region.contour.points, ClipperLib::ptClip, true);
        for (const Polygon& hole : region.holes)
            clipper.AddPath(hole.points, ClipperLib::ptClip, true);
    }

    ClipperLib::PolyTree tree;
    clipper.Execute(ClipperLib::ctDifference, tree, ClipperLib::pftNonZero, ClipperLib::pftNonZero);
    double total = 0.;
    ClipperLib::Paths paths;
    ClipperLib::OpenPathsFromPolyTree(tree, paths);
    for (auto& points : paths)
        total += Polyline(std::move(points)).length();
    return total;
}

} // namespace Slic3r
