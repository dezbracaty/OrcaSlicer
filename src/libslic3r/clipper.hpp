// Hackish wrapper around the ClipperLib library to compile the Clipper library using Slic3r's own Point type.

#ifndef slic3r_clipper_hpp

#ifdef clipper_hpp
#error "You should include the libslic3r/clipper.hpp before clipper/clipper.hpp"
#endif

#ifdef CLIPPERLIB_USE_XYZ
#error "Something went wrong. Using clipper.hpp with Slic3r Point type, but CLIPPERLIB_USE_XYZ is defined."
#endif

#define slic3r_clipper_hpp

#include "Point.hpp"

#define CLIPPERLIB_NAMESPACE_PREFIX		Slic3r
#define CLIPPERLIB_INTPOINT_TYPE    	Slic3r::Point

#include <clipper/clipper.hpp>

#undef clipper_hpp
#undef CLIPPERLIB_NAMESPACE_PREFIX
#undef CLIPPERLIB_INTPOINT_TYPE

#include "ExPolygon.hpp"

namespace Slic3r {
// Retain the certified fiber offset kernel's non-zero winding and hole nesting.
ExPolygons clipper6_union_to_expolygons(const ClipperLib::Paths& paths);
double clipper6_outside_length(const Polyline& line, const ExPolygons& area);
} // namespace Slic3r

#endif // slic3r_clipper_hpp
