#include "game/audio/state/listener_selection.h"
#include "game/math/vectors/vector_arithmetic.h"

namespace nfs::audio {
const ListenerSelectionTarget* PickBetterListener(
    const float* subject, unsigned char alternate, int* chosen,
    const ListenerSelectionSource& source) {
    volatile float measured[2] = {-1.0f, -1.0f};
    int count = *source.count;
    if (count == 0)
        return nullptr;
    if (count > 0) {
        int at = 0;
        do {
            const float* entry = alternate != 0 ? source.points[at]
                                                 : source.alternatePoints[at];
            measured[at] = static_cast<float>(math::Distance3(entry, subject));
            count = *source.count;
            ++at;
        } while (at < count);
        if (!(measured[0] < measured[1]) && !(measured[1] < 0.0f) &&
            measured[1] < measured[0]) {
            *chosen = 1;
            return source.targets[1];
        }
    }
    *chosen = 0;
    return source.targets[0];
}
} // namespace nfs::audio
