#include "game/anim/world_scene/animation_origin.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
volatile AnimationOriginPosition& Position() {
    return *reinterpret_cast<volatile AnimationOriginPosition*>(NFS_AT(data_0090DAA0));
}
volatile unsigned short& Heading() {
    return *reinterpret_cast<volatile unsigned short*>(NFS_AT(data_0090DA08));
}
}  // namespace

void AnimationOrigin::SetPosition(const AnimationOriginPosition& position, unsigned short heading) {
    const volatile unsigned words[] = {reinterpret_cast<unsigned>(&position), heading};
    EntryResult result;
    SetPositionArguments(words, result);
}

void AnimationOrigin::SetPositionArguments(const volatile unsigned* words, EntryResult& result) {
    const auto* const source = reinterpret_cast<const volatile AnimationOriginPosition*>(words[0]);
    const unsigned x = source->xWord;
    Position().xWord = x;
    const unsigned y = source->yWord;
    const unsigned short heading = *reinterpret_cast<const volatile unsigned short*>(words + 1);
    Position().yWord = y;
    const unsigned z = source->zWord;
    Position().zWord = z;
    Heading() = heading;
    result = {z, (x & 0xffff0000u) | heading, y};
}

bool AnimationOrigin::GetPosition(AnimationOriginPosition& position, unsigned short& heading, bool active) {
    const volatile unsigned words[] = {reinterpret_cast<unsigned>(&position),
                                      reinterpret_cast<unsigned>(&heading), static_cast<unsigned>(active)};
    EntryResult result;
    GetPositionArguments(words, result);
    return true;
}

void AnimationOrigin::GetPositionArguments(const volatile unsigned* words, EntryResult& result) {
    const unsigned char active = *reinterpret_cast<const volatile unsigned char*>(words + 2);
    auto* const destination = reinterpret_cast<volatile AnimationOriginPosition*>(words[0]);
    if (active != 0) {
        // This component alone passes through x87 in the original, including its
        // signaling-NaN conversion. The other two components are raw word copies.
        asm volatile("flds %1; fstps %0" : "=m"(destination->x) : "m"(Position().x) : "memory", "st");
        const unsigned y = Position().yWord;
        destination->yWord = y;
        const unsigned z = Position().zWord;
        destination->zWord = z;
        auto* const headingDestination = reinterpret_cast<volatile unsigned short*>(words[1]);
        const unsigned short heading = Heading();
        *headingDestination = heading;
        result = {(reinterpret_cast<unsigned>(headingDestination) & 0xffffff00u) | 1u,
                  (y & 0xffff0000u) | heading, z};
    } else {
        auto* const headingDestination = reinterpret_cast<volatile unsigned short*>(words[1]);
        destination->xWord = 0;
        destination->yWord = 0;
        destination->zWord = 0;
        *headingDestination = 0;
        result = {(reinterpret_cast<unsigned>(destination) & 0xffffff00u) | 1u,
                  0, reinterpret_cast<unsigned>(headingDestination)};
    }
}
}  // namespace nfs::anim
