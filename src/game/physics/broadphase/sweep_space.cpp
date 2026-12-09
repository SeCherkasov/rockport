#include "game/physics/broadphase/sweep.h"

#include "core/fill.h"
#if defined(__i386__)
#include "game/physics/broadphase/sweep_root_storage.h"
#endif

namespace nfs::physics {

#if defined(__i386__)
SweepSpace SweepSpace::Avoidance() {
    auto& roots = AvoidanceSweepRoots();
    return {&roots.xRoot, &roots.zRoot};
}

SweepSpace SweepSpace::Vehicles() {
    auto& roots = VehicleSweepRoots();
    return {&roots.xRoot, &roots.zRoot};
}

#endif

void SweepSpace::Sort() const {
    SweepEndpoint::Sort(*zRoot);
    SweepEndpoint::Sort(*xRoot);
}

OverlapCallback* SweepSpace::ForEachOverlap(unsigned char useX,
                                            OverlapCallback* callback,
                                            void* context) const {
    return ForEachOverlapArguments(useX, callback, context);
}

OverlapCallback* SweepSpace::ForEachOverlapArguments(const unsigned char& useX,
    OverlapCallback*& callbackArgument, void* const& context) const {
    unsigned char axis = static_cast<const volatile unsigned char&>(useX);
    SweepEndpoint* node = *(axis != 0 ? xRoot : zRoot);
    if (node == nullptr) return static_cast<OverlapCallback* const volatile&>(callbackArgument);
    OverlapCallback* const callback = static_cast<OverlapCallback* const volatile&>(callbackArgument);
#if defined(__i386__)
    using AliasedFloat = float __attribute__((may_alias));
    const volatile AliasedFloat& low =
        *reinterpret_cast<const volatile AliasedFloat*>(&callbackArgument);
#endif
    for (;
         node != nullptr; node = node->next) {
        if (node->owner != node) continue;
        auto* const interval = reinterpret_cast<SweepInterval*>(node);
        SweepEndpoint* const end = &interval->maximum;
        if (node->next == end) continue;
        const SweepBox* const box = interval->box;
        const SweepInterval& span = axis != 0 ? box->z : box->x;
        // Native enumeration reuses the callback's physical argument word
        // for the lower bound, keeping the callable itself separately.
        unsigned lowBits;
        float high;
        CopyWords(&lowBits, &span.minimum.pendingKey, 1);
        CopyWords(&high, &span.maximum.pendingKey, 1);
#if defined(__i386__)
        CopyWords(&callbackArgument, &lowBits, 1);
#else
        float low;
        CopyWords(&low,&lowBits,1);
#endif
        for (SweepEndpoint* other = node->next; other != end; other = other->next) {
            if (other->owner != other) continue;
            auto* const otherInterval = reinterpret_cast<SweepInterval*>(other);
            const SweepBox* const otherBox = otherInterval->box;
            const SweepInterval& otherSpan = axis != 0 ? otherBox->z : otherBox->x;
            const float first = otherSpan.minimum.pendingKey;
            const float last = otherSpan.maximum.pendingKey;
            if ((first >= low && first <= high) || (last >= low && last <= high) ||
                (first < low && last > high)) {
                void* const second = static_cast<const volatile SweepBox*>(otherBox)->owner;
                void* const currentContext = static_cast<void* const volatile&>(context);
                auto* const current = reinterpret_cast<SweepInterval*>(
                    static_cast<volatile SweepEndpoint*>(node)->owner);
                SweepBox* const firstBox = static_cast<volatile SweepInterval*>(current)->box;
                void* const firstOwner = static_cast<volatile SweepBox*>(firstBox)->owner;
                callback(firstOwner, second, currentContext);
                axis = static_cast<const volatile unsigned char&>(useX);
            }
        }
    }
    return callback;
}

}  // namespace nfs::physics
