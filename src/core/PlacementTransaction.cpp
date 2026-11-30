#include "PlacementTransaction.hpp"

#include <cmath>
#include <utility>

namespace geodecor {

bool validPlacement(const PlacementRecord& record) {
    return record.token != 0 &&
        record.objectId > 0 &&
        std::isfinite(record.x) &&
        std::isfinite(record.y);
}

bool intersects(const PlacementRect& a, const PlacementRect& b) {
    return a.left < b.right && b.left < a.right &&
        a.bottom < b.top && b.bottom < a.top;
}

bool isDuplicatePlacement(
    const PlacementRecord& candidate,
    const std::vector<PlacementRecord>& existing,
    double tolerance
) {
    if (!validPlacement(candidate) || !std::isfinite(tolerance) || tolerance < 0.0)
        return true;
    for (const auto& item : existing) {
        if (item.objectId == candidate.objectId &&
            std::abs(item.x - candidate.x) <= tolerance &&
            std::abs(item.y - candidate.y) <= tolerance)
            return true;
    }
    return false;
}

bool isSafePlacement(
    const PlacementRecord& candidate,
    const PlacementRect& candidateBounds,
    const std::vector<PlacementRect>& protectedBounds,
    const std::vector<PlacementRecord>& existing,
    double tolerance
) {
    if (!validPlacement(candidate) ||
        !std::isfinite(candidateBounds.left) ||
        !std::isfinite(candidateBounds.bottom) ||
        !std::isfinite(candidateBounds.right) ||
        !std::isfinite(candidateBounds.top) ||
        candidateBounds.left >= candidateBounds.right ||
        candidateBounds.bottom >= candidateBounds.top ||
        isDuplicatePlacement(candidate, existing, tolerance))
        return false;
    for (const auto& bounds : protectedBounds) {
        if (intersects(candidateBounds, bounds))
            return false;
    }
    return true;
}

bool PlacementTransaction::record(PlacementRecord placement) {
    if (!validPlacement(placement) ||
        isDuplicatePlacement(placement, m_placements))
        return false;
    m_placements.push_back(placement);
    return true;
}

std::vector<PlacementRecord> PlacementTransaction::takeForUndo() {
    std::vector<PlacementRecord> result;
    result.swap(m_placements);
    return result;
}

bool PlacementTransaction::empty() const {
    return m_placements.empty();
}

std::size_t PlacementTransaction::size() const {
    return m_placements.size();
}

} // namespace geodecor