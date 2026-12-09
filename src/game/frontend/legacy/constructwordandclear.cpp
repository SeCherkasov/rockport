#include "game/net/documents/web_offer_dispatch.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/original_data/objects.h"
#include "core/hook.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/location.h"

namespace nfs::shape5 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Sole immediate track-map completion consumer; the raw result remains opaque.
unsigned DispatchTrackMapLoaded(void* current) {
    auto* const self = *reinterpret_cast<frontend::UITrackMapStreamer**>(
        NFS_AT(bss_0091CA30));
    return frontend::UITrackMapStreamer::SetMapLoaded(
        self, reinterpret_cast<unsigned>(current));
}
// A constant goes in front of the two arguments, which change places on the
// way in. Nothing is taken off the stack after the call, so the target cleans
// its own three -- and the object goes on with them. The body never mentions
// ecx, which is exactly why it has to: whatever the caller put there is what
// the target reads as `this`, and a shape written stdcall drops it. `make
// livein` is the only check that can see that, and it did.
template <unsigned First, unsigned Target>
unsigned NFS_THISCALL LeadWithConst(void* self, void* a, void* b) {
    return CodeAt<unsigned NFS_THISCALL(void*, unsigned, void*, void*)>(
        Target)(self, First, b, a);
}

// The field is written and the object is handed on with nothing else. The call
// takes no stack argument of its own, which is why nothing is taken off after.
template <unsigned Field, unsigned Target>
unsigned NFS_THISCALL SetThenCall(void* self, void* value) {
    At<void*>(self, Field) = value;
    return CodeAt<unsigned NFS_THISCALL(void*)>(Target)(self);
}

// One constant argument and nothing else.
template <unsigned Arg, unsigned Target>
unsigned CallWithConst() {
    return CodeAt<unsigned(unsigned)>(Target)([]() -> unsigned {
        {
            static_assert(Arg == 0x0089b2c8u);
            return NFS_AT(rdata_0089B2C8);
        }
    }());
}

// The byte is written only when it differs. Whoever wrote this meant the write
// itself to be rare, not the value to be checked.
template <unsigned Field>
void NFS_THISCALL StoreByteIfDifferent(void* self, unsigned char value) {
    if (At<unsigned char>(self, Field) != value) {
        At<unsigned char>(self, Field) = value;
    }
}
// Whether the mask meets anything in the field. Only the low byte of the answer
// is written, as in the original.
template <unsigned Field>
unsigned char NFS_THISCALL FieldMeetsMask(void* self, unsigned mask) {
    return (At<unsigned>(self, Field) & mask) != 0 ? 1 : 0;
}

// A constructor: a word of its own, two empty fields and an empty byte.
template <unsigned First, unsigned A, unsigned B, unsigned C>
void* NFS_THISCALL ConstructWordAndClear(void* self) {
    At<unsigned>(self, 0) = []() -> unsigned {
        {
            static_assert(First == 0x008b68f0u);
            return ::nfs::net::WebOfferVtableAddress();
        }
    }();
    At<unsigned>(self, A) = 0u;
    At<unsigned>(self, B) = 0u;
    At<unsigned char>(self, C) = 0;
    return self;
}

// A constructor that fills two fields with a word meant to be recognised in a
// dump rather than read as a number, and then writes the table.
template <unsigned A, unsigned B, auto Vtable>
void* NFS_THISCALL ConstructWithPoison(void* self) {
    At<unsigned>(self, A) = 0xabadcafeu;
    At<unsigned>(self, B) = 0xabadcafeu;
    At<unsigned>(self, 0) = Vtable.Address();
    return self;
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x00503360, nfs::file::StreamPackEntryResidency::ReleaseTextureReferences);
NFS_DIAGNOSTIC_CODE(0x00503360, nfs::file::StreamPackEntryResidency::ReleaseTextureReferences);
NFS_BIND_CODE(0x0052c2a0, nfs::shape5::DispatchTrackMapLoaded);
NFS_DIAGNOSTIC_CODE(0x0052c2a0, nfs::shape5::DispatchTrackMapLoaded);
NFS_BIND_CODE(0x0056d540, nfs::shape5::FieldMeetsMask<0x8u>);
NFS_DIAGNOSTIC_CODE(0x0056d540, nfs::shape5::FieldMeetsMask<0x8u>);
NFS_BIND_CODE(0x005926f0, nfs::shape5::SetThenCall<0xb0u, 0x586dc0u>);
NFS_DIAGNOSTIC_CODE(0x005926f0, nfs::shape5::SetThenCall<0xb0u, 0x586dc0u>);
NFS_BIND_CODE(0x005ad540, nfs::shape5::ConstructWithPoison<0x4u, 0x8u, NFS_COPY_LOCATION(rdata_008A2C14, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x005ad540, nfs::shape5::ConstructWithPoison<0x4u, 0x8u, NFS_COPY_LOCATION(rdata_008A2C14, 0x10)>);
NFS_BIND_CODE(0x005bbb40, nfs::shape5::LeadWithConst<0x3u, 0x5b7880u>);
NFS_DIAGNOSTIC_CODE(0x005bbb40, nfs::shape5::LeadWithConst<0x3u, 0x5b7880u>);
NFS_BIND_CODE(0x005bbb60, nfs::shape5::LeadWithConst<0x2u, 0x5b7880u>);
NFS_DIAGNOSTIC_CODE(0x005bbb60, nfs::shape5::LeadWithConst<0x2u, 0x5b7880u>);
NFS_BIND_CODE(0x0078d0f0, nfs::shape5::ConstructWordAndClear<0x8b68f0u, 0x4u, 0x8u, 0xf0u>);
NFS_DIAGNOSTIC_CODE(0x0078d0f0, nfs::shape5::ConstructWordAndClear<0x8b68f0u, 0x4u, 0x8u, 0xf0u>);
NFS_BIND_CODE(0x007a1fa0, nfs::shape5::CallWithConst<0x89b2c8u, 0x591e90u>);
NFS_DIAGNOSTIC_CODE(0x007a1fa0, nfs::shape5::CallWithConst<0x89b2c8u, 0x591e90u>);

}  // namespace
