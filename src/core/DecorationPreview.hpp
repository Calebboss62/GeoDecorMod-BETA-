#pragma once

#include "DecorationEngine.hpp"

#include <cstddef>
#include <vector>

namespace geodecor {

// A validated, immutable description of one proposed editor preview marker.
// This is deliberately plain data: the editor renderer can consume it without
// giving the preview layer ownership of any level GameObject.
struct DecorationPreviewMarker {
    std::size_t sourceObjectIndex = 0;
    int sourceObjectId = -1;
    int decorationObjectId = -1;
    double x = 0.0;
    double y = 0.0;
};

struct DecorationPreviewReport {
    std::size_t sourceObjectCount = 0;
    std::size_t examinedSources = 0;
    std::size_t proposedDecorations = 0;
    std::size_t rejectedStaleProposals = 0;
    std::size_t blockedByClearance = 0;
    std::size_t skippedInvalidSources = 0;

    std::vector<DecorationPreviewMarker> markers;

    // A preview snapshot is data only and must never mutate a level.
    bool modifiesLevel = false;
};

// Copies only proposals that still refer to the same valid source object.
// Stale indices/IDs, invalid decoration IDs, and non-finite coordinates are
// rejected before any editor renderer sees them.
DecorationPreviewReport buildDecorationPreview(
    const LevelDocument& sourceLevel,
    const DecorationGenerationReport& generation
);

} // namespace geodecor
