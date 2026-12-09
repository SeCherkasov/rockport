#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/car/render/renderconn_pkt_heli_open.h"
#include "game/car/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



// RenderConn::Pkt_Heli_Open, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

}  // namespace

// 0x0068C690, 93 bytes. Constructor of the helicopter-open render packet:
// vtable 0x008AB148, the hash of the name (bStringHash 0x00460BF0, cdecl)
// at +0x4, the word at +0x8 and the byte at +0xC. The EH frame only
// unwinds. Thiscall, `ret 0xc`, answers this.
using Packet68c690HashFn = unsigned(const char* name);

void* NFS_THISCALL Construct_68c690(void* self, const char* name,
                                    unsigned word, unsigned char flag) {
    auto* const open = static_cast<::nfs::car::RenderConn_Pkt_Heli_Open*>(self);
    open->field_0 = NFS_AT(rdata_008AB148);
    const unsigned hash =
        ::nfs::Named<Packet68c690HashFn>(&::nfs::str::Hash)(name);
    open->field_8 = word;
    open->field_4 = hash;
    open->field_c = flag;
    return self;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0068c690, nfs::car::Construct_68c690);
NFS_DIAGNOSTIC_CODE(0x0068c690, nfs::car::Construct_68c690);
