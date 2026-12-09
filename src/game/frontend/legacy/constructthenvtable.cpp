#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/screen_presence.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"
#include "game/frontend/widgets/feobject.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend


namespace nfs::memory {

void HeapFree(void* block);

}  // namespace nfs::memory

namespace nfs::frontend {

void ClearSubtree(void* node);
void NFS_THISCALL Construct_5881c0(void* self, void* first, void* second);

}  // namespace nfs::frontend

namespace nfs::shape21 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Built by the base's constructor, given its own table, and told the third
// argument the base had no use for.
template <auto Vtable>
void* NFS_THISCALL ConstructThenVtable(void* self, void* first, void* second,
                                       void* third) {
    ::nfs::frontend::Construct_5881c0(self, first, second);
    At<unsigned>(self, 0) = Vtable.Address();
    At<void*>(self, 0x18) = third;
    return self;
}

template <unsigned Field>
void NFS_THISCALL HeapFreeFieldThenClear(void* self) {
    void* const value = At<void*>(self, Field);
    if (value != nullptr) {
        ::nfs::memory::HeapFree(value);
        At<void*>(self, Field) = nullptr;
    }
}

}  // namespace nfs::shape21

NFS_BIND_CODE(0x0051ef60, nfs::shape21::ConstructThenVtable<NFS_COPY_LOCATION(rdata_0089C334, 0x8)>);
NFS_DIAGNOSTIC_CODE(0x0051ef60, nfs::shape21::ConstructThenVtable<NFS_COPY_LOCATION(rdata_0089C334, 0x8)>);
NFS_BIND_CODE(0x0051f230, nfs::shape21::ConstructThenVtable<NFS_COPY_LOCATION(rdata_0089C3A4)>);
NFS_DIAGNOSTIC_CODE(0x0051f230, nfs::shape21::ConstructThenVtable<NFS_COPY_LOCATION(rdata_0089C3A4)>);
NFS_BIND_CODE(0x0051f450, nfs::shape21::ConstructThenVtable<NFS_COPY_LOCATION(rdata_0089C3CC, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x0051f450, nfs::shape21::ConstructThenVtable<NFS_COPY_LOCATION(rdata_0089C3CC, 0x10)>);
NFS_BIND_CODE(0x007ae620, nfs::shape21::ConstructThenVtable<NFS_COPY_LOCATION(rdata_008B79C0, 0x14)>);
NFS_DIAGNOSTIC_CODE(0x007ae620, nfs::shape21::ConstructThenVtable<NFS_COPY_LOCATION(rdata_008B79C0, 0x14)>);
NFS_BIND_CODE(0x007b3460, nfs::shape21::ConstructThenVtable<NFS_COPY_LOCATION(rdata_008B7A90, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x007b3460, nfs::shape21::ConstructThenVtable<NFS_COPY_LOCATION(rdata_008B7A90, 0x10)>);
NFS_BIND_CODE(0x0056dbb0, nfs::shape21::HeapFreeFieldThenClear<0x128u>);
NFS_DIAGNOSTIC_CODE(0x0056dbb0, nfs::shape21::HeapFreeFieldThenClear<0x128u>);
namespace nfs::stl {

unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);

}  // namespace nfs::stl

namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void* head, unsigned count);
}  // namespace nfs::stl

namespace nfs::frontend {
using ::nfs::stl::RingNodeAt_45d380;

void SetPair38_5155e0(void* self, unsigned first, unsigned second);

}  // namespace nfs::frontend

namespace nfs::shape21 {

// The two spellings of split-then-combine again, with the second call ours and
// reached by name. The pieces are words, not pointers: the second call takes
// them as the two halves of a pair.
void SplitThenSetPairHigh(void* self, unsigned value) {
    unsigned first = 0u;
    unsigned second = 0u;
    ::nfs::CodeAt<void(void*, unsigned*, unsigned*)>(0x00515520u)(self, &first,
                                                            &second);
    ::nfs::frontend::SetPair38_5155e0(self, value, second);
}

void SplitThenSetPairLow(void* self, unsigned value) {
    unsigned first = 0u;
    unsigned second = 0u;
    ::nfs::CodeAt<void(void*, unsigned*, unsigned*)>(0x00515520u)(self, &first,
                                                            &second);
    ::nfs::frontend::SetPair38_5155e0(self, first, value);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using RingNodeAt_45d380Fn = decltype(::nfs::stl::RingNodeAt_45d380);

// The n-th element of a ring, counted first and then walked, and answered as
// the four bytes in front of the node.
template <unsigned Field>
void* NFS_THISCALL RingElementAt(void* self, int index) {
    unsigned char* const ring = static_cast<unsigned char*>(self) + Field;
    const int count = static_cast<int>(::nfs::stl::RingPositionOf(ring,
                                                                 nullptr));
    if (index >= count) {
        return nullptr;
    }
    unsigned char* const node = static_cast<unsigned char*>(
        ::nfs::Named<RingNodeAt_45d380Fn>(&::nfs::stl::RingNodeAt_45d380)(ring,
                                                 static_cast<unsigned>(index)));
    if (node == nullptr) {
        return nullptr;
    }
    return node - 4;
}

}  // namespace nfs::shape21

NFS_BIND_CODE(0x0051a150, nfs::shape21::SplitThenSetPairHigh);
NFS_DIAGNOSTIC_CODE(0x0051a150, nfs::shape21::SplitThenSetPairHigh);
NFS_BIND_CODE(0x00564c10, nfs::shape21::SplitThenSetPairLow);
NFS_DIAGNOSTIC_CODE(0x00564c10, nfs::shape21::SplitThenSetPairLow);

NFS_BIND_CODE(0x00588220, nfs::shape21::RingElementAt<0x8u>);
NFS_DIAGNOSTIC_CODE(0x00588220, nfs::shape21::RingElementAt<0x8u>);
namespace nfs::shape21 {

// Built by a base that is handed two noughts, then three fields of its own.
template <auto Vtable>
void* NFS_THISCALL ConstructNilThenThree(void* self, void* first, void* second,
                                         void* third) {
    ::nfs::frontend::Construct_5881c0(self, nullptr, nullptr);
    At<void*>(self, 0x18) = first;
    At<unsigned>(self, 0) = Vtable.Address();
    At<void*>(self, 0x1c) = second;
    At<void*>(self, 0x20) = third;
    return self;
}

}  // namespace nfs::shape21

NFS_BIND_CODE(0x0051e220, nfs::shape21::ConstructNilThenThree<NFS_COPY_LOCATION(rdata_0089C2BC, 0x4)>);
NFS_DIAGNOSTIC_CODE(0x0051e220, nfs::shape21::ConstructNilThenThree<NFS_COPY_LOCATION(rdata_0089C2BC, 0x4)>);
NFS_BIND_CODE(0x0051e590, nfs::shape21::ConstructNilThenThree<NFS_COPY_LOCATION(rdata_0089C2D4, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x0051e590, nfs::shape21::ConstructNilThenThree<NFS_COPY_LOCATION(rdata_0089C2D4, 0x10)>);
namespace nfs::frontend {

void* NFS_THISCALL Construct_588100(void* self, unsigned argument);
unsigned FindOrFallback(unsigned key);

}  // namespace nfs::frontend

namespace nfs::shape21 {


// The count is read one higher than it stands, the name is looked up by its
// hash, and both go to the reporter along with the object's holder. MSVC left
// the count on the stack across the lookup, which is why only four bytes come
// off after it.
template <unsigned Key>
void NFS_THISCALL ReportNamedCount(void* self) {
    const unsigned count = At<unsigned>(self, 0x2c) + 1u;
    void* const holder = At<void*>(self, 0x10);
    const unsigned name = ::nfs::frontend::FindOrFallback(Key);
    ::nfs::frontend::FormatPackageText(
        holder, 0xb244cf71u, reinterpret_cast<const char*>(name), count);
}

// A constructor over the one at 0x00588100, with a vtable and the caller's
// second and third arguments at +0x14 and +0x18.
template <auto Vtable>
void* NFS_THISCALL ConstructThenTwoFields(void* self, unsigned argument,
                                          void* first, void* second) {
    ::nfs::frontend::Construct_588100(self, argument);
    At<unsigned>(self, 0) = Vtable.Address();
    At<void*>(self, 0x14) = first;
    At<void*>(self, 0x18) = second;
    return self;
}

}  // namespace nfs::shape21

NFS_BIND_CODE(0x00533310, nfs::shape21::ReportNamedCount<0x54eefec2u>);
NFS_DIAGNOSTIC_CODE(0x00533310, nfs::shape21::ReportNamedCount<0x54eefec2u>);
NFS_BIND_CODE(0x007a40b0, nfs::shape21::ReportNamedCount<0x63f6a01cu>);
NFS_DIAGNOSTIC_CODE(0x007a40b0, nfs::shape21::ReportNamedCount<0x63f6a01cu>);
NFS_BIND_CODE(0x0051d300, nfs::shape21::ConstructThenTwoFields<NFS_COPY_LOCATION(rdata_0089B890, 0x9ac)>);
NFS_DIAGNOSTIC_CODE(0x0051d300, nfs::shape21::ConstructThenTwoFields<NFS_COPY_LOCATION(rdata_0089B890, 0x9ac)>);
NFS_BIND_CODE(0x0051fd00, nfs::shape21::ConstructThenTwoFields<NFS_COPY_LOCATION(rdata_0089C40C, 0x8)>);
NFS_DIAGNOSTIC_CODE(0x0051fd00, nfs::shape21::ConstructThenTwoFields<NFS_COPY_LOCATION(rdata_0089C40C, 0x8)>);
namespace nfs::memory {

void HeapFree(void* block);

}  // namespace nfs::memory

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


// Asked and then told, both through the same global and with the same key. The
// original reloads the global for the second call rather than keeping it.
template <auto Key>
void TestThenAct_569cc0() {
    void* const registry = *reinterpret_cast<void**>(NFS_AT_INT(publishedFrontendController));
    if (::nfs::frontend::NameExists_516b50(registry, reinterpret_cast<const char*>(Key.Address()))) {
        frontend::ScreenPackageStack::Current()->PopUncontrolledPackage(
            reinterpret_cast<const char*>(Key.Address()));
    }
}

}  // namespace nfs::shape23

NFS_BIND_CODE(0x00569cc0, nfs::shape23::TestThenAct_569cc0<NFS_COPY_LOCATION(rdata_00897414)>);
NFS_DIAGNOSTIC_CODE(0x00569cc0, nfs::shape23::TestThenAct_569cc0<NFS_COPY_LOCATION(rdata_00897414)>);
NFS_BIND_CODE(0x007a2990, nfs::shape23::TestThenAct_569cc0<NFS_COPY_LOCATION(rdata_0089B2C8)>);
NFS_DIAGNOSTIC_CODE(0x007a2990, nfs::shape23::TestThenAct_569cc0<NFS_COPY_LOCATION(rdata_0089B2C8)>);
namespace nfs::shape24 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace


}  // namespace nfs::shape24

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

}  // namespace nfs::shape25

namespace nfs::stl {

unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);

}  // namespace nfs::stl

namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void* head, unsigned count);
}  // namespace nfs::stl

namespace nfs::shape26 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using RingNodeAt_45d380Fn = decltype(::nfs::stl::RingNodeAt_45d380);

// Built by the shared base, then given its own table and its own code. The
// four copies write the three fields in two different orders, which is only
// how the compiler scheduled them.
template <auto Vtable, unsigned Code>
void* NFS_THISCALL ConstructThenVtableAndCode(void* self) {
    static_cast<::nfs::frontend::FEObject*>(self)->Initialize();
    At<unsigned>(self, 0) = Vtable.Address();
    At<unsigned>(self, 0x5c) = 0u;
    At<unsigned>(self, 0x18) = Code;
    return self;
}

}  // namespace nfs::shape26

NFS_BIND_CODE(0x005bebc0,
            nfs::shape26::ConstructThenVtableAndCode<NFS_COPY_LOCATION(rdata_008A2DEC, 0x58), 0x9u>);
NFS_DIAGNOSTIC_CODE(0x005bebc0,
            nfs::shape26::ConstructThenVtableAndCode<NFS_COPY_LOCATION(rdata_008A2DEC, 0x58), 0x9u>);
NFS_BIND_CODE(0x005bee20,
            nfs::shape26::ConstructThenVtableAndCode<NFS_COPY_LOCATION(rdata_008A2DEC, 0x60), 0xau>);
NFS_DIAGNOSTIC_CODE(0x005bee20,
            nfs::shape26::ConstructThenVtableAndCode<NFS_COPY_LOCATION(rdata_008A2DEC, 0x60), 0xau>);
NFS_BIND_CODE(0x005bc1f0,
            nfs::shape26::ConstructThenVtableAndCode<NFS_COPY_LOCATION(rdata_008A2DEC, 0xc), 0x7u>);
NFS_DIAGNOSTIC_CODE(0x005bc1f0,
            nfs::shape26::ConstructThenVtableAndCode<NFS_COPY_LOCATION(rdata_008A2DEC, 0xc), 0x7u>);
namespace nfs::frontend {

void SelectEntryByKey(void* self, const void* key, char alsoClear);

}  // namespace nfs::frontend

namespace nfs::shape27 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A fresh record: its own table, three cleared words, and two words set to a
// value that is meant to be seen in a dump if anyone reads them unset.
template <auto Vtable>
void* NFS_THISCALL InitPoisoned(void* self) {
    At<unsigned>(self, 0x4) = 0xabadcafeu;
    At<unsigned>(self, 0x8) = 0xabadcafeu;
    At<unsigned>(self, 0x0) = Vtable.Address();
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    return self;
}

// The subtree is walked and then the entry under its key is picked out.
template <void (*Walk)(void*), unsigned Key>
void NFS_STDCALL WalkThenSelect(void* node) {
    Walk(node);
    ::nfs::frontend::SelectEntryByKey(node, reinterpret_cast<const void*>(Key),
                                      1);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using RingNodeAt_45d380Fn = decltype(::nfs::stl::RingNodeAt_45d380);

}  // namespace nfs::shape27

NFS_BIND_CODE(0x005af1f0, nfs::shape27::InitPoisoned<NFS_COPY_LOCATION(rdata_008A2C14, 0x1c)>);
NFS_DIAGNOSTIC_CODE(0x005af1f0, nfs::shape27::InitPoisoned<NFS_COPY_LOCATION(rdata_008A2C14, 0x1c)>);
NFS_BIND_CODE(0x00575810,
            nfs::shape27::WalkThenSelect<&::nfs::frontend::ClearSubtree,
                                         0x1ca7c0u>);
NFS_DIAGNOSTIC_CODE(0x00575810,
            nfs::shape27::WalkThenSelect<&::nfs::frontend::ClearSubtree,
                                         0x1ca7c0u>);
NFS_BIND_CODE(0x00575830,
            nfs::shape27::WalkThenSelect<&::nfs::frontend::MarkSubtree,
                                         0x16a259u>);
NFS_DIAGNOSTIC_CODE(0x00575830,
            nfs::shape27::WalkThenSelect<&::nfs::frontend::MarkSubtree,
                                         0x16a259u>);
