#include "core/original_data/shared/text_tokens.h"
#include "game/net/serial/serial_transport.h"
#include "platform/imports.h"
#include "platform/files.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::net { namespace {
template<class T> T& Global(unsigned p) { return *reinterpret_cast<T*>(p); }
const char* Text(unsigned p) { return reinterpret_cast<const char*>(p); }
bool SameBytes(const void* left, const void* right, unsigned count) {
    unsigned char equal;
    __asm__ volatile("repe cmpsb\n\tsete %0"
                     : "=&q"(equal), "+S"(left), "+D"(right), "+c"(count)
                     : : "cc", "memory");
    return equal != 0;
}
__attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
unsigned Length(const char* text) {
    const char* cursor = text;
    while (*cursor != 0) { ++cursor; __asm__("" : "+r"(cursor)); }
    return static_cast<unsigned>(cursor - text);
}
} // namespace
// 0x00857C50 -- expand the device name a connection was asked for. Anything
// but "localhost" is copied out as it stands, with a second terminator behind
// it; "localhost" is answered with the list of serial ports that open, which
// is why the four names stand on the stack as a NULL-ended list. The first
// argument is never read -- the original leaves the slot alone.
int SerialTransport::ListPorts(void*, const char* name, char* out, int size, char separator) {
    const char* ports[5];
    ports[0] = Text(NFS_AT(rdata_008C7674));
    ports[1] = Text(NFS_AT(rdata_008C766C));
    ports[2] = Text(NFS_AT(rdata_008C7664));
    ports[3] = Text(NFS_AT(rdata_008C765C));
    ports[4] = nullptr;

    out[0] = '*';
    out[1] = '\0';
    out[2] = '\0';
    if (name == nullptr || name[0] == '\0') { return -1; }
    if (size < 0x40) { return -6; }
    if (static_cast<unsigned>(size) < Length(name) + 2u) { return -6; }

    int (*const format)(char*, const char*, ...) =
        Global<int (*)(char*, const char*, ...)>(NFS_IMPORT_AT(wsprintfA));

    // Ten bytes, so the terminator of "localhost" is part of the comparison.
    if (!SameBytes(name, Text(NFS_AT(rdata_008C7050)), 10)) {
        format(out, Text(NFS_AT(rdata_008C7654)), name, 0);
        return 1;
    }

    auto const openFile = ::nfs::platform::files::CaptureOpen();
    auto const closeHandle = ::nfs::platform::CaptureCloseHandle();

    // The first name is tried without a test, as the original does (the
    // list is known to open with a name). Written as a plain `for`, the test
    // of ports[0] against null is folded by GCC into a comparison of
    // 0x008C5B88 with -0x1AEC, an address the original never names.
    char* cursor = out;
    int index = 0;
    do {
        void* const handle = openFile(ports[index], 0xc0000000u, 0, nullptr, 3,
                                      0x40000080u, nullptr);
        if (handle != reinterpret_cast<void*>(~0u)) {
            closeHandle(handle);
            if (cursor != out) {
                *cursor = separator;
                ++cursor;
            }
            cursor += format(cursor, Text(NFS_AT(singleStringFormat)), ports[index]);
        }
        ++index;
    } while (ports[index] != nullptr);
    cursor[0] = '\0';
    cursor[1] = '\0';
    return 1;
}

} // namespace nfs::net
NFS_BIND_CODE(0x00857c50,nfs::net::SerialTransport::ListPorts);
NFS_DIAGNOSTIC_CODE(0x00857c50,nfs::net::SerialTransport::ListPorts);
