#include "core/original_data/shared/text_tokens.h"
#include "game/sim/interface_index_storage.h"
#include "game/frontend/language/language_services.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/message/legacy/class_008a72f8.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}  // namespace nfs::frontend
namespace nfs::memory {
int Format_4647e0(char* buffer, int size, const char* format, ...);
}  // namespace nfs::memory
namespace nfs::message {
unsigned* MMiscSound__GetKind(unsigned* out);
}  // namespace nfs::message
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



namespace nfs::message {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using PlainFn = void NFS_THISCALL(void* self);

}  // namespace

// 0x00641A30. Thiscall (self), bare `ret`: the destructor behind the
// deleting wrapper 0x00643E00. The class table 0x008A72F8 goes in first.
// When the driver pair at 0x0092D884/0x0092D87C is live, the single-bit
// infraction code at +0x08 (1..0x80) picks one of eight localised strings,
// any other value the hash zero. The string is printed with "%s" into a
// 0x80-byte buffer, and the driver's slot 0x20 object is asked through its
// list at +0x04 for interface 0x00565AA0, whose slot 0x04 gets the text.
// Then an "Infraction" message of 0x14 bytes carrying +0x08 is delivered.
// The base table 0x008A66F8 closes the body; the EH frame only guards it.
using InfractionFormatFn = int(char* buffer, int size, const char* format,
                               ...);
using InfractionQueryFn = void* NFS_THISCALL(void* self);
using InfractionFindFn = void* NFS_THISCALL(void* list, unsigned key);
using InfractionShowFn = void NFS_THISCALL(void* self, const char* text);
using InfractionHashFn = unsigned(const char* text);
using InfractionKindFn = unsigned*(unsigned* out);

void NFS_THISCALL Destroy_641a30(void* self) {
    auto* const obj = static_cast<::nfs::message::Class_008A72F8*>(self);
    obj->field_0 = NFS_AT(rdata_008A72F0, __builtin_offsetof(::nfs::copy::Rdata_008A72F0, field_08));
    void* driver = nullptr;
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u) {
        driver = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
    }
    if (driver != nullptr) {
        unsigned hash = 0u;
        switch (obj->field_8) {
        case 0x01u: hash = 0x1f87313au; break;
        case 0x02u: hash = 0x6df08affu; break;
        case 0x04u: hash = 0x21857819u; break;
        case 0x08u: hash = 0x66432b02u; break;
        case 0x10u: hash = 0x3e1b41f3u; break;
        case 0x20u: hash = 0x98ac2baeu; break;
        case 0x40u: hash = 0xc03aa693u; break;
        case 0x80u: hash = 0x50f83c6cu; break;
        default: break;
        }
        char text[0x80];
        ::nfs::Named<InfractionFormatFn>(&::nfs::memory::Format_4647e0)(
            text, 0x80, reinterpret_cast<const char*>(NFS_AT(singleStringFormat)),
            ::nfs::frontend::language::LookupText(hash));
        void* const owner = Slot<InfractionQueryFn>(driver, 0x20)(driver);
        void* const found = ::nfs::Named<InfractionFindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(owner, 0x4), CodeAddress(0x00565aa0u));
        if (found != nullptr) {
            Slot<InfractionShowFn>(found, 0x4)(found, text);
        }
        const unsigned name = ::nfs::Named<InfractionHashFn>(&::nfs::HashString)(
            reinterpret_cast<const char*>(NFS_AT(rdata_008A7DB8)));
        const unsigned value = obj->field_8;
        unsigned kind = 0u;
        ::nfs::Named<InfractionKindFn>(&::nfs::message::MMiscSound__GetKind)(&kind);
        alignas(4) unsigned char message[0x14];
        At<unsigned>(message, 0x0) = kind;
        At<unsigned>(message, 0x8) = 0x14u;
        At<unsigned>(message, 0xc) = 0u;
        At<unsigned>(message, 0x10) = value;
        At<unsigned>(message, 0x4) = name;
        ::nfs::Named<PlainFn>(&::nfs::frontend::Hermes_Message_Deliver)(message);
    }
    obj->field_0 = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00641a30, nfs::message::Destroy_641a30);
NFS_DIAGNOSTIC_CODE(0x00641a30, nfs::message::Destroy_641a30);
