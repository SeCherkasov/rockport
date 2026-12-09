#include "game/string/byte_string.h"
#include "game/net/sessions/reporting_sessions.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/legacy/reportingserviceprefix.h"
#include "game/net/transport/callback_registry.h"
#include "game/runtime/locale/text_case.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
namespace {
// 0x0085D140 clears a block whose size is not known until it is computed, so
// the original splits the fill into whole words and the odd bytes after them,
// sharing the cursor between the two runs. It is always a multiple of four in
// practice -- both 0xB0 and 0x248 are -- but the second run is written out
// because the original writes it out.
inline void ZeroBytes(void* destination, unsigned size) {
    void* to = destination;
    unsigned words = size >> 2;
    unsigned value = 0;
    __asm__ __volatile__("rep stosl"
                         : "+D"(to), "+c"(words), "+a"(value)
                         :
                         : "memory");
    unsigned bytes = size & 3u;
    __asm__ __volatile__("rep stosb"
                         : "+D"(to), "+c"(bytes), "+a"(value)
                         :
                         : "memory");
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0085D140. cdecl, five stack arguments, plain `ret`.
//
// The DWORD allocation request is count * 0xB0 + 0x248; entry zero starts
// at +0x198, and the count is kept at +0x194. This arithmetic does not prove
// a capacity bound for arbitrary counts. The name is copied into
// thirty-two bytes at +0x08 and lower-cased under the thread locale
// once the two words in front of it are in place.
//
// The fourth argument is a callback and is the only one that is defaulted:
// missing, it becomes the one-byte `ret` at 0x0085C200. The fifth goes beside
// it at +0x04 whether or not the fourth was supplied.
//
// The rest is constants: ten seconds -- 0x3A98 milliseconds -- at +0xDC and
// +0xE0, a one at +0x174 and +0x180, a three at +0x2C and a kilobyte at +0x30,
// and the name of the service at 0x008C7ADC copied into forty-eight bytes at
// +0x3C. The last thing the body does is register 0x0085D110 against the block
// it just built.
void* ReportingSessions::Create(const char* name, void* owner, int count, void* callback,
                                void* context) {
    const unsigned size =
        static_cast<unsigned>(count) * 0xb0u + 0x248u;

    void* const self = ::nfs::memory::AllocateNetworkBlock(size);
    if (self == nullptr) {
        return nullptr;
    }
    ZeroBytes(self, size);

    ::nfs::str::bytes::CopyPaddedTerminated(reinterpret_cast<char*>(static_cast<ReportingServicePrefix*>(self)->field_08), name, 0x20u);

    static_cast<ReportingServicePrefix*>(self)->field_28 = owner;
    static_cast<ReportingServicePrefix*>(self)->field_194 = count;

    static_cast<ReportingServicePrefix*>(self)->field_00 =
        callback != nullptr
            ? callback
            : ::nfs::OpaqueAt<void>(CodeAddress(0x0085c200u));
    static_cast<ReportingServicePrefix*>(self)->field_04 = context;

    ::nfs::runtime::LocaleTextCase::Lowercase(
        reinterpret_cast<char*>(static_cast<ReportingServicePrefix*>(self)->field_08));

    const unsigned timeout = 0x3a98u;
    static_cast<ReportingServicePrefix*>(self)->field_dc = timeout;
    static_cast<ReportingServicePrefix*>(self)->field_e0 = timeout;

    const unsigned one = 1u;
    static_cast<ReportingServicePrefix*>(self)->field_174 = one;
    static_cast<ReportingServicePrefix*>(self)->field_180 = one;

    static_cast<ReportingServicePrefix*>(self)->field_2c = 3u;
    static_cast<ReportingServicePrefix*>(self)->field_30 = 0x400u;

    ::nfs::str::bytes::CopyPaddedTerminated(reinterpret_cast<char*>(static_cast<ReportingServicePrefix*>(self)->field_3c),
        ::nfs::OpaqueAt<const char>(NFS_AT(rdata_008C7ADC)), 0x30u);

    CallbackRegistry::Add(&ReportingSessions::TurnWhenLive, self);
    return self;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0085d140, nfs::net::ReportingSessions::Create);
NFS_DIAGNOSTIC_CODE(0x0085d140, nfs::net::ReportingSessions::Create);
