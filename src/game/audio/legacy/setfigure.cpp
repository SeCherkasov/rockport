#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/device/audio_library_mutex.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int SetChannelFigure_81d5f2(int recordId, int channel, float figure);
}  // namespace nfs::audio



// SetFigure, EA library unit 14.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007F841A, 74 bytes. Sets the figure of the channel whose record id
// is at +0x0C: an id of -1 answers 0. Under the library lock
// (0x0081BCCB/0x0081BCD9) the argument, taken unsigned (fild with 2^32
// added when negative), times 1/127 (0x00890BF0) is rounded to float and
// handed to 0x0081D5F2 with channel -1; the id is read after the lock is
// taken. thiscall, `ret 0x4`; answers the setter's answer.
using Lock7f841aFn = int();
using Figure7f841aFn = int(int recordId, int channel, float figure);

int NFS_THISCALL SetFigure_7f841a(void* self, unsigned value) {
    if (At<int>(self, 0xc) == -1) {
        return 0;
    }
    ::nfs::audio::AudioLibraryMutex::Enter();
    const float figure = static_cast<float>(
        static_cast<long double>(value) * NFS_OBJ(earlySharedFloatOneOver127));
    const int answer =
        ::nfs::Named<Figure7f841aFn>(&::nfs::audio::SetChannelFigure_81d5f2)(At<int>(self, 0xc), -1, figure);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return answer;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007f841a, nfs::audio::SetFigure_7f841a);
NFS_DIAGNOSTIC_CODE(0x007f841a, nfs::audio::SetFigure_7f841a);
