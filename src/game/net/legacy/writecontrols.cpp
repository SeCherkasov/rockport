#include "game/net/legacy/bitstreamrecord.h"
#include "game/frontend/online/onlineracer.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/legacy/onlinemanager.h"
#include "core/original_data/shared/objects.h"

// WriteControls, zWorld.obj.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007415D0. The player's controls written into a bit stream. The head of the
// list at +0x04 is filled in first if it is empty: the entry the index names
// swaps places with the one at +0x08, and the chosen entry is told its own
// index in the byte at +0x1148.
//
// The eight fields that follow come out of the object 0x0091CF90 leads to and
// go out at the widths the original gives them -- eight bits, then four single
// bits, then eight, sixteen and eight, then a whole word through the wider
// writer, and eight zero bits to close.
int NFS_THISCALL WriteControls_7415d0(void* self, int index, void* stream) {
    auto* const obj = static_cast<OnlineManager*>(self);

    if (obj->field_4 == nullptr) {
        if (index != 0) {
            At<void*>(self, 0x08 + 4u * static_cast<unsigned>(index)) =
                obj->field_8;
            obj->field_8 = nullptr;
        }
        void* const chosen =
            At<void*>(self, 0x08 + 4u * static_cast<unsigned>(index));
        obj->field_4 = chosen;
        static_cast<::nfs::frontend::OnlineRacer*>(chosen)->field_1148 = static_cast<unsigned char>(index);
    }

    void* const owner = NFS_OBJ(bss_0091CF90, .field_00);
    ::nfs::net::BitStreamRecord::Write(stream, At<unsigned char>(owner, 0x168),
        8);
    ::nfs::net::BitStreamRecord::Write(stream, At<unsigned char>(owner, 0x143),
        1);
    ::nfs::net::BitStreamRecord::Write(stream, At<unsigned char>(owner, 0x15f),
        1);
    ::nfs::net::BitStreamRecord::Write(stream, At<unsigned char>(owner, 0x142),
        1);
    ::nfs::net::BitStreamRecord::Write(stream, At<unsigned char>(owner, 0x191),
        8);
    ::nfs::net::BitStreamRecord::Write(stream, At<unsigned char>(owner, 0x190),
        0x10);
    ::nfs::net::BitStreamRecord::Write(stream, At<unsigned char>(owner, 0x192),
        8);
    ::nfs::net::BitStreamRecord::Write(stream, At<unsigned>(owner, 0x194), 32);
    ::nfs::net::BitStreamRecord::Write(stream, 0u, 8);
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007415d0, nfs::net::WriteControls_7415d0);
NFS_DIAGNOSTIC_CODE(0x007415d0, nfs::net::WriteControls_7415d0);
