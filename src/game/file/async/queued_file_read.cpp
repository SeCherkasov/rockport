#include "game/file/async/queued_file_read.h"
#include "game/file/async/queuedfile.h"
#include "game/math/precision_arithmetic.h"
#include <cstdint>

namespace nfs::file {
namespace {
int Add(int a, unsigned b) { return std::bit_cast<int>(static_cast<unsigned>(a) + b); }
}
void QueuedFile::BeginRead(QueuedReadTiming& timing, QueuedFileReadServices& services) {
    const auto now = game::ReadFrameBudget(timing.frames, timing.started, timing.clock);
    const auto elapsed = math::WithPrecision([&]<class Real>() {
        return math::RoundCalculation<Real>(now - timing.origin);
    });
    const int requested = length;
    startTime = math::StoreCalculation32(elapsed);
    if (requested == 0) {
        state = 2;
        return;
    }
    void* const stream = services.Open(name, 1, 1);
    if (stream == nullptr) {
        state = 3;
        return;
    }
    int many = Add(length, 0u - static_cast<unsigned>(bytesRead));
    if (many > maxReadBytes) many = maxReadBytes;
    const int streamLength = services.Length(stream);
    const int limit = streamLength < 0 ? 0 : streamLength;
    const int where = Add(offset, static_cast<unsigned>(bytesRead));
    if (Add(where, static_cast<unsigned>(many)) > limit) {
        state = 3;
    } else {
        state = 1;
        services.Position(stream, where);
        if (services.Length(stream) >= 0) {
            const auto address = reinterpret_cast<std::uintptr_t>(destination) +
                                 static_cast<unsigned>(bytesRead);
            services.QueueRead(stream, reinterpret_cast<void*>(address), many, *this);
        }
        bytesRead = Add(bytesRead, static_cast<unsigned>(many));
    }
    if (services.Pending(stream) > 0) {
        services.Orphan(stream);
        return;
    }
    services.Destroy(stream);
    services.Release(stream);
}
} // namespace nfs::file
