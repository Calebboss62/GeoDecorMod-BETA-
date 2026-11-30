#pragma once

#include <cstddef>
#include <vector>

namespace geodecor {

struct PlacementRecord {
    std::size_t token = 0;
    int objectId = -1;
    double x = 0.0;
    double y = 0.0;
};

struct PlacementRect {
    double left = 0.0;
    double bottom = 0.0;
    double right = 0.0;
    double top = 0.0;
};

bool validPlacement(const PlacementRecord& record);
bool intersects(const PlacementRect& a, const PlacementRect& b);
bool isDuplicatePlacement(
    const PlacementRecord& candidate,
    const std::vector<PlacementRecord>& existing,
    double tolerance = 0.01
);
bool isSafePlacement(
    const PlacementRecord& candidate,
    const PlacementRect& candidateBounds,
    const std::vector<PlacementRect>& protectedBounds,
    const std::vector<PlacementRecord>& existing,
    double tolerance = 0.01
);

class PlacementTransaction {
public:
    bool record(PlacementRecord placement);
    std::vector<PlacementRecord> takeForUndo();
    bool empty() const;
    std::size_t size() const;

private:
    std::vector<PlacementRecord> m_placements;
};

} // namespace geodecor