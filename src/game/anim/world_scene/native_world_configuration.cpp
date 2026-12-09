#include <bit>

#include "game/anim/controllers/world_controller.h"
#include "game/anim/world_scene/world_configuration.h"
#include "game/math/f32_nan_selection.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/vectors/vector_arithmetic.h"

namespace nfs::anim {
void InitializeWorldPlaybackControl(WorldPlaybackConfiguration& configuration) {
    auto* target = configuration.controller;
    *reinterpret_cast<volatile unsigned*>(target->unknown1c) = configuration.nodeFlags;
    auto* animation = configuration.animation;
    configuration.controller->speedWord = animation->speedWord;
    auto* current = configuration.controller;
    if (current->speed == 0) current->speedWord = 0x3f800000u;
    auto* first = configuration.animation;
    const volatile math::Calculation firstSpan = first->firstBlendSpan;
    auto* firstTarget = configuration.controller;
    const unsigned firstFlags = firstTarget->flags;
    firstTarget->firstBlendSpan = static_cast<float>(firstSpan);
    firstTarget->flags = firstFlags | 0x80u;
    auto* second = configuration.animation;
    const volatile math::Calculation secondSpan = second->secondBlendSpan;
    auto* secondTarget = configuration.controller;
    const unsigned secondFlags = secondTarget->flags;
    secondTarget->secondBlendSpan = static_cast<float>(secondSpan);
    secondTarget->flags = secondFlags | 0x100u;
}
void ConfigureWorldPlaybackControl(WorldPlaybackConfiguration& configuration,
                                   volatile unsigned* scratch) {
    auto* range = configuration.animation;
    auto* current = configuration.controller;
    if (static_cast<unsigned char>(range->flags) & 0x40u) {
        const unsigned last = range->lastFrame, first = range->firstFrame;
        current->flags = current->flags | 0x40u;
        current->firstFrame = first;
        current->lastFrame = last;
    }
    auto* phaseRecord = configuration.animation;
    if (phaseRecord->flags & 0x200u) {
        auto* controller = configuration.controller;
        scratch[0] = 0x69babe69u;
        const unsigned rangeWord = math::WithPrecision([&]<class Real> {
            const auto length = math::Calculation(controller->length);
            const auto scaled = math::RoundCalculation<Real>(length * .033333335f);
            const auto speed = math::Calculation(controller->speed);
            const float rate = controller->frameRate;
            const auto duration = math::RoundCalculation<Real>(speed * rate);
            const auto quotient = math::RoundCalculation<Real>(scaled / duration);
            const auto range = math::RoundCalculation<Real>(quotient * .5f);
            unsigned answer = std::bit_cast<unsigned>(math::StoreCalculation32(range));
            unsigned selected = 0;
            const float inputs[] = {float(length), float(speed), rate};
            for (float input : inputs) {
                const unsigned bits = std::bit_cast<unsigned>(input);
                if ((bits & 0x7fffffffu) > 0x7f800000u) {
                    const unsigned quiet = bits | 0x400000u;
                    selected = selected
                                   ? math::SelectLoadedFloatNaN(selected, quiet, quiet)
                                   : quiet;
                }
            }
            return selected ? selected : answer;
        });
        const auto phase = math::RandomScaledFrom_45d9e0(std::bit_cast<float>(rangeWord),
                                                         const_cast<unsigned*>(scratch));
        auto* target = configuration.controller;
        const unsigned oldFlags = target->flags;
        target->secondBlendSpan = static_cast<float>(phase);
        target->flags = oldFlags | 0x100u;
    }
    auto* startRecord = configuration.animation;
    if (startRecord->flags & 0x400u) {
        auto* controller = configuration.controller;
        scratch[1] = 0x69babe69u;
        const unsigned length = controller->lengthWord;
        scratch[0] = length;
        const auto start = math::RandomScaledFrom_45d9e0(
            std::bit_cast<float>(length), const_cast<unsigned*>(scratch + 1));
        scratch[0] = std::bit_cast<unsigned>(math::StoreCalculation32(start));
        configuration.controller->SeekWord(scratch[0]);
    }
    auto* final = configuration.animation;
    if (final->firstOverride || final->secondOverride) {
        auto* first = configuration.controller;
        first->flags = first->flags & ~8u;
        auto* second = configuration.controller;
        second->flags = second->flags | 0x810u;
    }
}
// 4491E0: all marker resources remain borrowed and names remain external data.
PlaybackMarker* ClosestPlaybackMarker(PlaybackCandidates& candidates, unsigned key,
                                      const float* origin, int* matched, float* score,
                                      int heading) {
    const int count = candidates.count;
    if (count <= 0) return nullptr;
    int slot = 0;
    while (candidates.keys[slot].key != key)
        if (++slot >= count) return nullptr;
    const int index = candidates.keys[slot].nameIndex;
    const char* name = candidates.name(candidates.owner, index);
    if (!name || !*name) return nullptr;
    const unsigned hash = candidates.hash(name);
    candidates.rebuild(candidates.owner, hash);
    auto* node = candidates.markers.next;
    float best = -1;
    int matches = 0;
    PlaybackMarker* found = nullptr;
    math::WithPrecision([&]<class Real> {
        while (node != &candidates.markers) {
            if (node->hash == hash) {
                const unsigned stored = node->heading;
                unsigned difference = stored - static_cast<unsigned>(heading);
                if (static_cast<unsigned short>(difference) > 0x8000u)
                    difference = static_cast<unsigned>(heading) - stored;
                const int span = static_cast<unsigned short>(difference);
                const auto scaled = math::IntegerFloatProduct<Real>(span, 0x1p-16f);
                const float penalty = math::StoreCalculation32(
                    math::RoundCalculation<Real>(scaled * candidates.headingPenalty));
                const auto total = math::RoundCalculation<Real>(
                    math::Distance3(node->position, origin) + penalty);
                if (!found || total < best) {
                    best = math::StoreCalculation32(total);
                    found = node;
                    if (matched) *matched = matches;
                    if (score) *score = math::StoreCalculation32(total);
                }
                ++matches;
            }
            node = node->next;
        }
    });
    return found;
}
}  // namespace nfs::anim
