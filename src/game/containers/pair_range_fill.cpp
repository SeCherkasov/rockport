#include "game/containers/pair_range.h"

namespace nfs::containers {
namespace {
struct __attribute__((may_alias)) PairFillValue {
    volatile unsigned first;
    volatile unsigned second;
};
static_assert(sizeof(PairFillValue) == 8);

void PublishValue(unsigned destinationAddress, const PairFillValue* value) {
    auto* destination = reinterpret_cast<PairFillValue*>(destinationAddress);
    destination->first = value->first;
    // The second source word is read after the first destination publication.
    destination->second = value->second;
}
}  // namespace

void* PairRange::Fill(void* first, void* last, const void* value) {
    unsigned output = reinterpret_cast<unsigned>(first);
    const unsigned end = reinterpret_cast<unsigned>(last);
    const auto* source = static_cast<const PairFillValue*>(value);
    while (output != end) {
        PublishValue(output, source);
        output += 8u;
    }
    return reinterpret_cast<void*>(output);
}

void* PairRange::FillCount(void* destination, unsigned count, const void* value) {
    // Native returns the zero count in EAX before loading either pointer.
    if (count == 0u) {
        return nullptr;
    }
    unsigned output = reinterpret_cast<unsigned>(destination);
    const auto* source = static_cast<const PairFillValue*>(value);
    do {
        if (output != 0u) {
            PublishValue(output, source);
        }
        output += 8u;
        --count;
    } while (count != 0u);
    return reinterpret_cast<void*>(output);
}
}  // namespace nfs::containers
