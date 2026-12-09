#include "game/attrib/keys/nameindex.h"
#include "core/original_data/location.h"
#include "game/sim/clock.h"
#include "game/input/replay/session.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/opaque.h"
#include "game/init/legacy/class_008a71a8.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::input {
unsigned GetData_660100(unsigned expected, unsigned unused);
}  // namespace nfs::input
namespace nfs::lua {
void* PushNewTable_60e2e0(void* state);
}  // namespace nfs::lua



// The 0x00622EE0..0x00626E00 block, minus everything wrapped in an exception
// frame.
//
// Almost all of it is one form. The game builds a message object on the
// caller's frame and hands it to a dispatcher; the body that fills the object
// takes `this` in ecx, copies its stack arguments into the object one dword at
// a time starting at +0x08, writes a vtable pointer at +0x00 and the object's
// own length at +0x04, and gives `this` back in eax. Nothing else happens, so
// the whole row is six templates over the vtable, the length and the number of
// words -- everything else about those functions is identical, register for
// register.
//
// What is skipped and why: nineteen of the forty-five addresses in the batch
// open an SEH frame (`push 0xffffffff / push <scope> / mov eax,fs:0x0`) to run
// a destructor on a throw, and this module is built without unwinding.
// 0x006231F0 and 0x006253F0 are reached through OriginalAt from src/game/message/legacy/recorders.cpp and
// from the DestroyAndAccount row in shapes5.cpp; replacing either would send
// those calls back into us instead of into the game.
//
// Six of the callees are ours already and are called by name rather than by
// address, because our own jump stands at the first byte of each: going through
// OriginalAt would come straight back here.


namespace nfs::message {
unsigned* MSetCopAutoSpawnMode__GetKind(unsigned* out);
}  // namespace nfs::message




namespace nfs::message {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// The plain form, once per argument count.
//
//     mov eax,ecx / mov ecx,[esp+4] / mov [eax+8],ecx / ... /
//     mov [eax+4],<length> / mov [eax],<vtable> / ret <4*count>
//
// MSVC interleaves the loads with the stores and puts the two header words
// wherever a slot happens to be free, which is why the header appears in the
// middle of some of these and at the end of others; no store depends on any
// other, so the order is not part of the meaning. `this` stays in eax from the
// first instruction to the last and is the answer the caller gets.
template <auto Vtable, unsigned Size>
void* NFS_THISCALL Construct3(void* self, unsigned first, unsigned second,
                              unsigned third) {
    At<unsigned>(self, 0x00) = Vtable.Address();
    At<unsigned>(self, 0x04) = Size;
    At<unsigned>(self, 0x08) = first;
    At<unsigned>(self, 0x0c) = second;
    At<unsigned>(self, 0x10) = third;
    return self;
}

template <auto Vtable, unsigned Size>
void* NFS_THISCALL Construct5(void* self, unsigned first, unsigned second,
                              unsigned third, unsigned fourth,
                              unsigned fifth) {
    At<unsigned>(self, 0x00) = Vtable.Address();
    At<unsigned>(self, 0x04) = Size;
    At<unsigned>(self, 0x08) = first;
    At<unsigned>(self, 0x0c) = second;
    At<unsigned>(self, 0x10) = third;
    At<unsigned>(self, 0x14) = fourth;
    At<unsigned>(self, 0x18) = fifth;
    return self;
}

template <auto Vtable, unsigned Size>
void* NFS_THISCALL Construct7(void* self, unsigned first, unsigned second,
                              unsigned third, unsigned fourth, unsigned fifth,
                              unsigned sixth, unsigned seventh) {
    At<unsigned>(self, 0x00) = Vtable.Address();
    At<unsigned>(self, 0x04) = Size;
    At<unsigned>(self, 0x08) = first;
    At<unsigned>(self, 0x0c) = second;
    At<unsigned>(self, 0x10) = third;
    At<unsigned>(self, 0x14) = fourth;
    At<unsigned>(self, 0x18) = fifth;
    At<unsigned>(self, 0x1c) = sixth;
    At<unsigned>(self, 0x20) = seventh;
    return self;
}

template <auto Vtable, unsigned Size>
void* NFS_THISCALL Construct8(void* self, unsigned first, unsigned second,
                              unsigned third, unsigned fourth, unsigned fifth,
                              unsigned sixth, unsigned seventh,
                              unsigned eighth) {
    At<unsigned>(self, 0x00) = Vtable.Address();
    At<unsigned>(self, 0x04) = Size;
    At<unsigned>(self, 0x08) = first;
    At<unsigned>(self, 0x0c) = second;
    At<unsigned>(self, 0x10) = third;
    At<unsigned>(self, 0x14) = fourth;
    At<unsigned>(self, 0x18) = fifth;
    At<unsigned>(self, 0x1c) = sixth;
    At<unsigned>(self, 0x20) = seventh;
    At<unsigned>(self, 0x24) = eighth;
    return self;
}

template <auto Vtable, unsigned Size>
void* NFS_THISCALL Construct10(void* self, unsigned first, unsigned second,
                               unsigned third, unsigned fourth, unsigned fifth,
                               unsigned sixth, unsigned seventh,
                               unsigned eighth, unsigned ninth,
                               unsigned tenth) {
    At<unsigned>(self, 0x00) = Vtable.Address();
    At<unsigned>(self, 0x04) = Size;
    At<unsigned>(self, 0x08) = first;
    At<unsigned>(self, 0x0c) = second;
    At<unsigned>(self, 0x10) = third;
    At<unsigned>(self, 0x14) = fourth;
    At<unsigned>(self, 0x18) = fifth;
    At<unsigned>(self, 0x1c) = sixth;
    At<unsigned>(self, 0x20) = seventh;
    At<unsigned>(self, 0x24) = eighth;
    At<unsigned>(self, 0x28) = ninth;
    At<unsigned>(self, 0x2c) = tenth;
    return self;
}

template <auto Vtable, unsigned Size>
void* NFS_THISCALL Construct11(void* self, unsigned first, unsigned second,
                               unsigned third, unsigned fourth, unsigned fifth,
                               unsigned sixth, unsigned seventh,
                               unsigned eighth, unsigned ninth, unsigned tenth,
                               unsigned eleventh) {
    auto* const obj = static_cast<::nfs::init::Class_008A71A8*>(self);
    obj->field_0 = Vtable.Address();
    obj->field_4 = Size;
    At<unsigned>(self, 0x08) = first;
    obj->field_c = second;
    obj->field_10 = third;
    obj->field_14 = fourth;
    obj->field_18 = fifth;
    obj->field_1c = sixth;
    obj->field_20 = seventh;
    obj->field_24 = eighth;
    obj->field_28 = ninth;
    obj->field_2c = tenth;
    obj->field_30 = eleventh;
    return self;
}

// The same form with one argument that is a byte and not a word: the original
// moves it with `mov cl,BYTE PTR [esp+0xc]` and stores it with
// `mov BYTE PTR [eax+0x10],cl`, so +0x11..+0x13 are left as they were.
void* NFS_THISCALL EPlayerShift_EPlayerShift(void* self, unsigned first, unsigned second,
                                    unsigned char third, unsigned fourth,
                                    unsigned fifth) {
    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A7164, __builtin_offsetof(::nfs::copy::Rdata_008A7164, field_10));
    At<unsigned>(self, 0x04) = 0x20u;
    At<unsigned>(self, 0x08) = first;
    At<unsigned>(self, 0x0c) = second;
    At<unsigned char>(self, 0x10) = third;
    At<unsigned>(self, 0x14) = fourth;
    At<unsigned>(self, 0x18) = fifth;
    return self;
}

// Three words with no header at all: this one writes +0x00, +0x04 and +0x08 and
// nothing else, so whatever the object is it is not one of the row above.
void* NFS_THISCALL Construct_626cb0(void* self, unsigned first, unsigned second,
                                    unsigned third) {
    At<unsigned>(self, 0x00) = first;
    At<unsigned>(self, 0x08) = second;
    At<unsigned>(self, 0x04) = third;
    return self;
}

// The object gets a name hash the game caches for itself, and its length lives
// at +0x08 here rather than at +0x04. The hash comes back through a pointer
// argument, not in eax; only the low byte of the caller's word is kept.
void* NFS_THISCALL Construct_624c80(void* self, unsigned first) {
    unsigned identifier;
    ::nfs::message::MSetCopAutoSpawnMode__GetKind(&identifier);
    At<unsigned>(self, 0x00) = identifier;
    At<unsigned>(self, 0x04) = 0;
    At<unsigned>(self, 0x08) = 0x14u;
    At<unsigned>(self, 0x0c) = 0;
    At<unsigned char>(self, 0x10) = static_cast<unsigned char>(first);
    return self;
}

// A slot in the table at 0x008F66D0, next to two that are a bare `ret`. It
// hands back one float out of the image through the fifth argument and reports
// success. Only al is set in the original; the four words before the out
// parameter are never read, and are named here only to put it where the
// original finds it.
//
// 0x006E8DE0 is ours (nfs::math::LoadGlobal9885d8).
bool StoreGlobalFloat_626960(void*, void*, void*, void*, float* out) {
    *out = ::nfs::sim::SimulationClock::ElapsedSeconds();
    return true;
}

// A walk over the pairs at 0x008F6728 looking for the word at +0x00 of the
// argument. Two things decide the shape. The second word of the first pair is
// tested before anything is read out of `this`, so an empty table answers
// without touching the argument. And the guard word is read from the pair
// *ahead* -- `mov edx,[eax+0xc]` comes before `add eax,8` -- so the walk stops
// one pair past the last live one and answers with that.
//
// The base goes through the barrier because the walk is over a literal address:
// without it the unrolled compares become one absolute address each, and only
// the base is an address the original ever names.
void* NFS_THISCALL FindEntry_626cd0(void* self) {
    ::nfs::copy::Data_008F6728_Row* entry = ::nfs::OpaqueAt<::nfs::copy::Data_008F6728_Row>(NFS_AT(data_008F6728));
    if (entry->string == nullptr) {
        return entry;
    }
    const unsigned key = At<unsigned>(self, 0x00);
    while (entry->id != key) {
        const NfsPtr guard = (entry + 1)->string;
        ++entry;
        if (guard == nullptr) {
            break;
        }
    }
    return entry;
}

// A name looked up in the collection at 0x009203C8, with 0x8A as the answer for
// a name that is not there. The collection is handed to our own replacement of
// 0x005D05A0 through the barrier: without it the literal would be inlined into
// the callee's own offsets and every one of them would become an address of its
// own.
int LookupOrDefault_626cf0(const char* name) {
    const int found = ::nfs::attrib::NameIndex::FindIdentifierByName(
        ::nfs::OpaqueAt<::nfs::attrib::NameIndex>(NFS_AT(bss_009203C8)), name);
    return found == -1 ? 0x8a : found;
}

// The word the query at 0x00660100 answers with is not a number here but the
// bits of a float: the original spills eax to the stack and reads the slot back
// with `fld DWORD PTR`, which is a reinterpretation and not a conversion.
float Fetch_626d30(unsigned key) {
    union {
        unsigned bits;
        float    value;
    } held;
    held.bits = ::nfs::replay::CurrentSession().Read(0x20u, key);
    return held.value;
}

// The same channel written to instead of read from.
void Emit_626d50(unsigned first, unsigned second) {
    ::nfs::replay::CurrentSession().Record(first, 0x20, second);
}

// Written only when the reader at 0x0064C9B0 says there is nobody listening,
// and a flag byte cleared either way.
//
void Emit_626de0() {
    if (::nfs::replay::PlaybackStateWord() == 0u) {
        ::nfs::CodeAt<void(unsigned, unsigned, unsigned)>(0x00660200u)(
            0xffffffffu, 8u, 2u);
    }
    *reinterpret_cast<unsigned char*>(NFS_AT_INT(bss_0092038A)) = 0;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00623270, nfs::message::Construct7<NFS_COPY_LOCATION(rdata_008A7000, 0x10), 0x30u>);
NFS_DIAGNOSTIC_CODE(0x00623270, nfs::message::Construct7<NFS_COPY_LOCATION(rdata_008A7000, 0x10), 0x30u>);
NFS_BIND_CODE(0x00623bc0, nfs::message::EPlayerShift_EPlayerShift);
NFS_DIAGNOSTIC_CODE(0x00623bc0, nfs::message::EPlayerShift_EPlayerShift);
NFS_BIND_CODE(0x00623c40, nfs::message::Construct11<NFS_COPY_LOCATION(rdata_008A7194, 0x14), 0x40u>);
NFS_DIAGNOSTIC_CODE(0x00623c40, nfs::message::Construct11<NFS_COPY_LOCATION(rdata_008A7194, 0x14), 0x40u>);
NFS_BIND_CODE(0x00623e70, nfs::message::Construct8<NFS_COPY_LOCATION(rdata_008A71D4, 0x10), 0x30u>);
NFS_DIAGNOSTIC_CODE(0x00623e70, nfs::message::Construct8<NFS_COPY_LOCATION(rdata_008A71D4, 0x10), 0x30u>);
NFS_BIND_CODE(0x00623ee0, nfs::message::Construct5<NFS_COPY_LOCATION(rdata_008A71EC, 0x18), 0x20u>);
NFS_DIAGNOSTIC_CODE(0x00623ee0, nfs::message::Construct5<NFS_COPY_LOCATION(rdata_008A71EC, 0x18), 0x20u>);
NFS_BIND_CODE(0x006249e0, nfs::message::Construct3<NFS_COPY_LOCATION(rdata_008A7380, 0x10), 0x20u>);
NFS_DIAGNOSTIC_CODE(0x006249e0, nfs::message::Construct3<NFS_COPY_LOCATION(rdata_008A7380, 0x10), 0x20u>);
NFS_BIND_CODE(0x00624c20, nfs::message::Construct5<NFS_COPY_LOCATION(rdata_008A73D0, 0x10), 0x20u>);
NFS_DIAGNOSTIC_CODE(0x00624c20, nfs::message::Construct5<NFS_COPY_LOCATION(rdata_008A73D0, 0x10), 0x20u>);
NFS_BIND_CODE(0x00624c80, nfs::message::Construct_624c80);
NFS_DIAGNOSTIC_CODE(0x00624c80, nfs::message::Construct_624c80);
NFS_BIND_CODE(0x00625430, nfs::message::Construct10<NFS_COPY_LOCATION(rdata_008A7598, 0x10), 0x30u>);
NFS_DIAGNOSTIC_CODE(0x00625430, nfs::message::Construct10<NFS_COPY_LOCATION(rdata_008A7598, 0x10), 0x30u>);
NFS_BIND_CODE(0x006259a0, nfs::message::Construct7<NFS_COPY_LOCATION(rdata_008A76D8, 0x14), 0x30u>);
NFS_DIAGNOSTIC_CODE(0x006259a0, nfs::message::Construct7<NFS_COPY_LOCATION(rdata_008A76D8, 0x14), 0x30u>);
NFS_BIND_CODE(0x00626960, nfs::message::StoreGlobalFloat_626960);
NFS_DIAGNOSTIC_CODE(0x00626960, nfs::message::StoreGlobalFloat_626960);
NFS_BIND_CODE(0x00626cb0, nfs::message::Construct_626cb0);
NFS_DIAGNOSTIC_CODE(0x00626cb0, nfs::message::Construct_626cb0);
NFS_BIND_CODE(0x00626cd0, nfs::message::FindEntry_626cd0);
NFS_DIAGNOSTIC_CODE(0x00626cd0, nfs::message::FindEntry_626cd0);
NFS_BIND_CODE(0x00626cf0, nfs::message::LookupOrDefault_626cf0);
NFS_DIAGNOSTIC_CODE(0x00626cf0, nfs::message::LookupOrDefault_626cf0);
NFS_BIND_CODE(0x00626d30, nfs::message::Fetch_626d30);
NFS_DIAGNOSTIC_CODE(0x00626d30, nfs::message::Fetch_626d30);
NFS_BIND_CODE(0x00626d50, nfs::message::Emit_626d50);
NFS_DIAGNOSTIC_CODE(0x00626d50, nfs::message::Emit_626d50);
NFS_BIND_CODE(0x00626de0, nfs::message::Emit_626de0);
NFS_DIAGNOSTIC_CODE(0x00626de0, nfs::message::Emit_626de0);
