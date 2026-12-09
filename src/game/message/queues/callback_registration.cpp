#include "game/containers/word_range.h"
#include "game/message/queues/action_queue_registrations.h"
#include "game/message/queues/actionqueue.h"
#include "game/stl/vectors/vector.h"
#include "core/hook.h"

#include <bit>

namespace nfs::stl {
struct Res_6474c0;
template <class T> void NFS_THISCALL Reserve(Vector* self, unsigned count);
struct Ops_646d60;
extern template void NFS_THISCALL InsertN<Ops_646d60>(Vector*, unsigned*, unsigned, const unsigned*);
}

namespace nfs::message {
namespace {

unsigned WordCount(const unsigned* past, const unsigned* first) {
    const unsigned bytes = reinterpret_cast<unsigned>(past) -
                           reinterpret_cast<unsigned>(first);
    return static_cast<unsigned>(std::bit_cast<int>(bytes) >> 2);
}

}  // namespace

void RegisterActionQueueCallbacks(stl::Vector& handlers) {
    constexpr unsigned kTarget = 0x20d60dbfu;
    unsigned answers[kActionQueueRegistrationCount];
    for (unsigned index = 0; index != kActionQueueRegistrationCount; ++index) {
        const auto& entry = kActionQueueRegistrations[index];
        answers[index] = entry.subscribe(entry.PostWord(), kTarget, 0u);
    }

    // Complete all subscriptions before reserving or publishing any IDs.
    stl::Reserve<stl::Res_6474c0>(&handlers, kActionQueueRegistrationCount);
    volatile stl::Vector& live = handlers;
    for (const unsigned& answer : answers) {
        const unsigned* const first = live.first;
        const unsigned size = first != nullptr ? WordCount(live.last, first) : 0u;
        if (first != nullptr && size < WordCount(live.end, first)) {
            unsigned* const last = live.last;
            containers::FillWords(last, 1u, &answer);
            live.last = reinterpret_cast<unsigned*>(reinterpret_cast<unsigned>(last) + 4u);
        } else {
            stl::InsertN<stl::Ops_646d60>(&handlers, live.last, 1u, &answer);
        }
    }
}

void PostAll_648590(stl::Vector* self) {
    RegisterActionQueueCallbacks(*self);
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00648590, nfs::message::PostAll_648590);
NFS_DIAGNOSTIC_CODE(0x00648590, nfs::message::PostAll_648590);
