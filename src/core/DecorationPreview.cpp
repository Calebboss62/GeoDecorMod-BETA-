#include "DecorationPreview.hpp"

#include <cmath>

namespace geodecor {

DecorationPreviewReport buildDecorationPreview(
    const LevelDocument& sourceLevel,
    const DecorationGenerationReport& generation
) {
    DecorationPreviewReport preview;
    preview.sourceObjectCount = sourceLevel.objects.size();
    preview.examinedSources = generation.examinedSources;
    preview.blockedByClearance = generation.blockedByClearance;
    preview.skippedInvalidSources = generation.skippedInvalidSources;

    preview.markers.reserve(generation.decorations.size());

    for (const auto& proposal : generation.decorations) {
        if (proposal.sourceObjectIndex >= sourceLevel.objects.size() ||
            proposal.decorationObjectId <= 0 ||
            !std::isfinite(proposal.x) ||
            !std::isfinite(proposal.y)) {
            preview.rejectedStaleProposals++;
            continue;
        }

        const auto& source = sourceLevel.objects[proposal.sourceObjectIndex];
        const auto sourceId = source.integer(1);

        if (!sourceId ||
            *sourceId <= 0 ||
            *sourceId != proposal.sourceObjectId) {
            preview.rejectedStaleProposals++;
            continue;
        }

        preview.markers.push_back({
            proposal.sourceObjectIndex,
            proposal.sourceObjectId,
            proposal.decorationObjectId,
            proposal.x,
            proposal.y
        });
    }

    preview.proposedDecorations = preview.markers.size();
    return preview;
}

} // namespace geodecor
