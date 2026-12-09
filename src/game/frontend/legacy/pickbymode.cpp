#include "game/frontend/widgets/feobject.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/original_data/objects.h"
#include "game/frontend/widgets/icon_panel_item.h"
#include "game/frontend/widgets/fe_toggle_widget.h"
#include "game/frontend/manager/manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



namespace nfs::shape21 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// One of two constants, picked by a mode read out of a global object. The
// original tests the mode against two, then three, then five in turn, and only
// five falls through to the first constant: every other value, the two named
// among them, reaches the second.
template <auto WhenFive, auto Otherwise>
float PickByMode() {
    const unsigned mode = ::nfs::frontend::FEManager::Current()->GarageType();
    if (mode == 5u) {
        return *reinterpret_cast<const float*>(WhenFive.Address());
    }
    return *reinterpret_cast<const float*>(Otherwise.Address());
}

}  // namespace nfs::shape21

NFS_BIND_CODE(0x007a20d0, nfs::shape21::PickByMode<NFS_COPY_LOCATION(rdata_008B71D8), NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x007a20d0, nfs::shape21::PickByMode<NFS_COPY_LOCATION(rdata_008B71D8), NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x007a2100, nfs::shape21::PickByMode<NFS_COPY_LOCATION(rdata_008B71DC), NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x007a2100, nfs::shape21::PickByMode<NFS_COPY_LOCATION(rdata_008B71DC), NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x007a2130, nfs::shape21::PickByMode<NFS_COPY_LOCATION(rdata_008B71E0), NFS_COPY_LOCATION(rdata_008B71A8)>);
NFS_DIAGNOSTIC_CODE(0x007a2130, nfs::shape21::PickByMode<NFS_COPY_LOCATION(rdata_008B71E0), NFS_COPY_LOCATION(rdata_008B71A8)>);
NFS_BIND_CODE(0x007a21b0, nfs::shape21::PickByMode<NFS_COPY_LOCATION(rdata_008B71E8), NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x007a21b0, nfs::shape21::PickByMode<NFS_COPY_LOCATION(rdata_008B71E8), NFS_COPY_LOCATION(sharedFloatZero)>);

namespace nfs::shape21 {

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

// A constructor with two float literals after the vtable: -145.0 at +0x1C and
// -65.0 at +0x20. They are written as their words, because that is what the
// original writes and a decimal spelling would have to round back to it.
template <auto Vtable>
void* NFS_THISCALL ConstructThenTwoFloats(void* self, unsigned char flag) {
    static_cast<::nfs::frontend::FEToggleWidget*>(self)->Initialize(flag);
    At<unsigned>(self, 0) = Vtable.Address();
    At<unsigned>(self, 0x1c) = 0xc3110000u;
    At<unsigned>(self, 0x20) = 0xc2820000u;
    return self;
}

}  // namespace nfs::shape21

NFS_BIND_CODE(0x0051ef30, nfs::shape21::ConstructHashedThenTail<NFS_COPY_LOCATION(rdata_0089C334)>);
NFS_DIAGNOSTIC_CODE(0x0051ef30, nfs::shape21::ConstructHashedThenTail<NFS_COPY_LOCATION(rdata_0089C334)>);
NFS_BIND_CODE(0x005205b0, nfs::shape21::ConstructThenTwoFloats<NFS_COPY_LOCATION(rdata_0089C520)>);
NFS_DIAGNOSTIC_CODE(0x005205b0, nfs::shape21::ConstructThenTwoFloats<NFS_COPY_LOCATION(rdata_0089C520)>);
NFS_BIND_CODE(0x005206c0, nfs::shape21::ConstructThenTwoFloats<NFS_COPY_LOCATION(rdata_0089C520, 0x3c)>);
NFS_DIAGNOSTIC_CODE(0x005206c0, nfs::shape21::ConstructThenTwoFloats<NFS_COPY_LOCATION(rdata_0089C520, 0x3c)>);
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

// The name is hashed first and the record is given the number, never the text.
template <unsigned Target>
void NFS_THISCALL HashThenForward(void* self, const char* name,
                                  unsigned extra) {
    const unsigned key = ::nfs::str::HashUpperUnsigned(name);
    CodeAt<void NFS_THISCALL(void*, unsigned, unsigned)>(Target)(self, key,
                                                                    extra);
}

// The message goes out under its own code and the record remembers that it
// went by raising one bit.
template <unsigned Code>
void NFS_THISCALL EmitThenSetBit(void* self, unsigned first, unsigned second) {
    // 0x005B7EE0 is ours -- src/game/frontend/animation/animstate.cpp,
    // WriteVector2_5b7ee0 -- so this has to be CodeAt: OriginalAt on an
    // address we have replaced comes back into us, and here that is not a
    // complaint but a recursion until the stack runs out.
    ::nfs::frontend::FEObject::WriteVector2Storage(static_cast<::nfs::frontend::FEObject*>(self), Code, reinterpret_cast<const float*>(first), second);
    At<unsigned>(self, 0x1c) |= 0x400000u;
}

}  // namespace nfs::shape25

NFS_BIND_CODE(0x0052f790,
            nfs::shape25::ForwardTwoFields<0xcu, 0x18u, 0x515380u,
                                           0xcu, 0x1cu, 0x515450u>);
NFS_DIAGNOSTIC_CODE(0x0052f790,
            nfs::shape25::ForwardTwoFields<0xcu, 0x18u, 0x515380u,
                                           0xcu, 0x1cu, 0x515450u>);
NFS_BIND_CODE(0x005baba0, nfs::shape25::HashThenForward<0x5b6890u>);
NFS_DIAGNOSTIC_CODE(0x005baba0, nfs::shape25::HashThenForward<0x5b6890u>);
NFS_BIND_CODE(0x005bb8b0, nfs::shape25::HashThenForward<0x5bb850u>);
NFS_DIAGNOSTIC_CODE(0x005bb8b0, nfs::shape25::HashThenForward<0x5bb850u>);
NFS_BIND_CODE(0x0050dbf0, nfs::shape25::EmitThenSetBit<0x5u>);
NFS_DIAGNOSTIC_CODE(0x0050dbf0, nfs::shape25::EmitThenSetBit<0x5u>);
NFS_BIND_CODE(0x0050dc20, nfs::shape25::EmitThenSetBit<0x6u>);
NFS_DIAGNOSTIC_CODE(0x0050dc20, nfs::shape25::EmitThenSetBit<0x6u>);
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

NFS_BIND_CODE(0x00511800, nfs::shape26::AnswerByKey<0x2du, 0x911ab364u>);
NFS_DIAGNOSTIC_CODE(0x00511800, nfs::shape26::AnswerByKey<0x2du, 0x911ab364u>);
namespace nfs::shape27 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The record is entered under its name and marked as entered. The mark goes
// in before the call, which is the only order the two have between them.
template <auto Name, unsigned Target, unsigned Flag>
void RegisterThenFlag(void* record) {
    At<unsigned char>(record, Flag) = 1u;
    CodeAt<void(unsigned, unsigned, void*, unsigned)>(0x507dc0)(
        Name.Address(), CodeAddress(Target), record, 0u);
}

}  // namespace nfs::shape27

NFS_BIND_CODE(0x0055a260,
            nfs::shape27::RegisterThenFlag<NFS_COPY_LOCATION(rdata_0089B128), 0x546480u, 0x5u>);
NFS_DIAGNOSTIC_CODE(0x0055a260,
            nfs::shape27::RegisterThenFlag<NFS_COPY_LOCATION(rdata_0089B128), 0x546480u, 0x5u>);
