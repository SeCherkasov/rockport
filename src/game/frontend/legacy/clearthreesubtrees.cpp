#include "game/frontend/widgets/icon_panel_item.h"
#include "game/init/build_identity.h"
#include "game/input/bindings/action_binding_runtime.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/garage/feshoppingcartitem.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/location.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* AcquireSharedRecord_634370();
}  // namespace nfs::frontend



namespace nfs::frontend {

void ClearSubtree(void* node);

}  // namespace nfs::frontend

namespace nfs::sweep31 {

// game/message/events/eventhandlerat.cpp: 0x0065DBC0 is ours now, so it goes by name
// -- through the address the call would meet our own jump and come back. The
// original leaves a slot number in eax; the caller here only hands it on.
// game/frontend/legacy/clipagainstaxis.cpp: 0x005739D0 is ours now. Its third argument
// is a byte and not a pointer -- the original reads it with `mov al,[esp+0x10]`
// -- so the two shapes below forward a byte too, which is what their own
// callers were pushing all along.

void NFS_THISCALL SelectNodeState_5739d0(void* self, void* record,
                                         char alsoSecond);

}  // namespace nfs::sweep31

namespace nfs::shape21 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace


}  // namespace nfs::shape21

namespace nfs::shape21 {

// The block goes back only for a tag inside one range and not equal to one
// value inside it; the field is emptied either way.
void NFS_THISCALL FEResponse_ReleaseParam(void* self) {
    const unsigned tag = At<unsigned>(self, 0);
    if (tag >= 0x200u && tag <= 0x204u && tag != 0x203u) {
        ::nfs::memory::runtime::Release(At<void*>(self, 4));
    }
    At<void*>(self, 4) = nullptr;
}

// The input module is acquired before measuring the serialized binding records.
// The native size entry does not read the device passed in ECX.
unsigned NFS_THISCALL cFrontendDatabase_GetUserProfileSaveSize(void* /*self*/, unsigned char flag) {
    // The original sets 0x735 unconditionally and only replaces it when the
    // flag is zero: `mov esi,0x735; jne past; mov esi,0x59f9`. Spelled the
    // other way round it is the same shape and the wrong number.
    const unsigned base = (flag != 0) ? 0x735u : 0x59f9u;
    ::nfs::Named<void*()>(&::nfs::frontend::AcquireSharedRecord_634370)();
    return (::nfs::input::ActionBindingTable::kProfileBindingBytes + 0x825u) * 0x13u + base;
}

}  // namespace nfs::shape21

NFS_BIND_CODE(0x005b00e0, nfs::shape21::FEResponse_ReleaseParam);
NFS_DIAGNOSTIC_CODE(0x005b00e0, nfs::shape21::FEResponse_ReleaseParam);
NFS_BIND_CODE(0x005b6dc0, nfs::shape21::FEResponse_ReleaseParam);
NFS_DIAGNOSTIC_CODE(0x005b6dc0, nfs::shape21::FEResponse_ReleaseParam);

NFS_BIND_CODE(0x0057faa0, nfs::shape21::cFrontendDatabase_GetUserProfileSaveSize);
NFS_DIAGNOSTIC_CODE(0x0057faa0, nfs::shape21::cFrontendDatabase_GetUserProfileSaveSize);
NFS_BIND_CODE(0x0057fd90, nfs::shape21::cFrontendDatabase_GetUserProfileSaveSize);
NFS_DIAGNOSTIC_CODE(0x0057fd90, nfs::shape21::cFrontendDatabase_GetUserProfileSaveSize);
namespace nfs::frontend {

void SetField24_515b90(void* object, unsigned value);

}  // namespace nfs::frontend

namespace nfs::shape21 {

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using SetField24_515b90Fn = decltype(::nfs::frontend::SetField24_515b90);

// One call always, and a second one only when the neighbour is there; the
// second takes a field out of each of the two.
void NFS_THISCALL AddThenSetField(void* self, void* other, char extra) {
    ::nfs::sweep31::SelectNodeState_5739d0(self, other, extra);
    if (other != nullptr) {
        ::nfs::Named<SetField24_515b90Fn>(&::nfs::frontend::SetField24_515b90)(
            At<void*>(self, 0xc),
            reinterpret_cast<unsigned>(At<void*>(other, 0xc)));
    }
}

template <unsigned Target>
void NFS_THISCALL AddThenCopyField(void* self, void* other, char extra) {
    ::nfs::sweep31::SelectNodeState_5739d0(self, other, extra);
    if (other != nullptr) {
        CodeAt<void(void*, void*)>(Target)(At<void*>(self, 0xc),
                                           At<void*>(other, 0xc));
    }
}

}  // namespace nfs::shape21

NFS_BIND_CODE(0x00573b00, nfs::shape21::AddThenSetField);
NFS_DIAGNOSTIC_CODE(0x00573b00, nfs::shape21::AddThenSetField);
NFS_BIND_CODE(0x00573b50, nfs::shape21::AddThenCopyField<0x515c00u>);
NFS_DIAGNOSTIC_CODE(0x00573b50, nfs::shape21::AddThenCopyField<0x515c00u>);

namespace nfs::shape21 {

// Six of the word's values answer yes. They are compared one after another and
// all six jump to the same `mov al,1`, so the disjunction is the whole body.
bool StateIsOneOfSix() {
    const unsigned state = ::nfs::init::BuildIdentity::ReadRegion();
    return state == 1u || state == 5u || state == 6u || state == 7u
        || state == 8u || state == 9u;
}

// The hashed constructor with a null where its last argument would be, then a
// vtable and the third argument at +0x4C.
template <auto Vtable>
void* NFS_THISCALL ConstructHashedThenTail(void* self, unsigned key,
                                           void* first, void* second) {
    static_cast<::nfs::frontend::IconPanelItem*>(self)->Initialize(key, first, nullptr);
    At<unsigned>(self, 0) = Vtable.Address();
    At<void*>(self, 0x4c) = second;
    return self;
}

}  // namespace nfs::shape21

NFS_BIND_CODE(0x0064a020, nfs::shape21::StateIsOneOfSix);
NFS_DIAGNOSTIC_CODE(0x0064a020, nfs::shape21::StateIsOneOfSix);
NFS_BIND_CODE(0x0064a110, nfs::shape21::StateIsOneOfSix);
NFS_DIAGNOSTIC_CODE(0x0064a110, nfs::shape21::StateIsOneOfSix);
NFS_BIND_CODE(0x007aa880, nfs::shape21::ConstructHashedThenTail<NFS_COPY_LOCATION(rdata_008B75A4, 0xc)>);
NFS_DIAGNOSTIC_CODE(0x007aa880, nfs::shape21::ConstructHashedThenTail<NFS_COPY_LOCATION(rdata_008B75A4, 0xc)>);
namespace nfs::shape22 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape22

namespace nfs::shape23 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape23

namespace nfs::shape24 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape24

namespace nfs::str {

unsigned HashUpperUnsigned(const char* text);

}  // namespace nfs::str

namespace nfs::frontend {

void MarkSubtree(void* node);

}  // namespace nfs::frontend

namespace nfs::shape25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Two fields of the record handed to two subroutines. The original leaves the
// first call's arguments on the stack and takes both lots off after the
// second; that is only how MSVC folds two cdecl clean-ups into one.
template <unsigned FirstBase, unsigned FirstArgument, unsigned FirstTarget,
          unsigned SecondBase, unsigned SecondArgument, unsigned SecondTarget>
void NFS_THISCALL ForwardTwoFields(void* self) {
    CodeAt<void(unsigned, unsigned)>(FirstTarget)(
        At<unsigned>(self, FirstBase), At<unsigned>(self, FirstArgument));
    CodeAt<void(unsigned, unsigned)>(SecondTarget)(
        At<unsigned>(self, SecondBase), At<unsigned>(self, SecondArgument));
}



// Two children walked by the same walk. The first is always there; the second
// is asked about.
template <void (*Walk)(void*)>
void NFS_THISCALL WalkTwoFields(void* self) {
    Walk(At<void*>(self, 0x2c));
    void* const second = At<void*>(self, 0x24);
    if (second != nullptr) { Walk(second); }
}

}  // namespace nfs::shape25

NFS_BIND_CODE(0x00594f70,
            nfs::shape25::ForwardTwoFields<0x2cu, 0x4cu, 0x515c00u,
                                           0x30u, 0x50u, 0x515c00u>);
NFS_DIAGNOSTIC_CODE(0x00594f70,
            nfs::shape25::ForwardTwoFields<0x2cu, 0x4cu, 0x515c00u,
                                           0x30u, 0x50u, 0x515c00u>);
NFS_BIND_CODE(0x00574340,
            nfs::shape25::WalkTwoFields<&::nfs::frontend::ClearSubtree>);
NFS_DIAGNOSTIC_CODE(0x00574340,
            nfs::shape25::WalkTwoFields<&::nfs::frontend::ClearSubtree>);
NFS_BIND_CODE(0x00574370,
            nfs::shape25::WalkTwoFields<&::nfs::frontend::MarkSubtree>);
NFS_DIAGNOSTIC_CODE(0x00574370,
            nfs::shape25::WalkTwoFields<&::nfs::frontend::MarkSubtree>);
namespace nfs::shape26 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// One key answered with all bits set, and only while the record's own byte
// says so; anything else gets the fallback it came with.
template <unsigned Flag, unsigned Key>
unsigned NFS_THISCALL AnswerByKey(void* self, unsigned key,
                                  unsigned fallback) {
    if (At<unsigned char>(self, Flag) != 0 && key == Key) {
        return 0xffffffffu;
    }
    return fallback;
}

}  // namespace nfs::shape26

NFS_BIND_CODE(0x00511540, nfs::shape26::AnswerByKey<0x14au, 0x7b6b89d7u>);
NFS_DIAGNOSTIC_CODE(0x00511540, nfs::shape26::AnswerByKey<0x14au, 0x7b6b89d7u>);
namespace nfs::shape27 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Four words copied in, the last one first. The record itself comes back.
void* NFS_THISCALL CopyFourWordsBack(void* self, const void* source) {
    const unsigned char* const from = static_cast<const unsigned char*>(source);
    At<unsigned>(self, 0xc) = *reinterpret_cast<const unsigned*>(from + 0xc);
    At<unsigned>(self, 0x8) = *reinterpret_cast<const unsigned*>(from + 0x8);
    At<unsigned>(self, 0x4) = *reinterpret_cast<const unsigned*>(from + 0x4);
    At<unsigned>(self, 0x0) = *reinterpret_cast<const unsigned*>(from + 0x0);
    return self;
}

}  // namespace nfs::shape27

NFS_BIND_CODE(0x005b2e10, nfs::shape27::CopyFourWordsBack);
NFS_DIAGNOSTIC_CODE(0x005b2e10, nfs::shape27::CopyFourWordsBack);
NFS_BIND_CODE(0x005b3d40, nfs::shape27::CopyFourWordsBack);
NFS_DIAGNOSTIC_CODE(0x005b3d40, nfs::shape27::CopyFourWordsBack);
