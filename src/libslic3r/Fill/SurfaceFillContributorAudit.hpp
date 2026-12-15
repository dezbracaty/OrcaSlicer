#ifndef slic3r_SurfaceFillContributorAudit_hpp_
#define slic3r_SurfaceFillContributorAudit_hpp_

#include "../ExPolygon.hpp"

namespace Slic3r {

class SurfaceFillContributorAudit {
public:
    void add(const ExPolygons& domain);
    void check(const ExPolygons& expected) const;

private:
    Polygons m_contributor_polygons;
    ExPolygons m_accumulated;
    double m_overlap_area_mm2 = 0.0;
};

} // namespace Slic3r

#endif
