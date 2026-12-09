#include "core/field.h"
#include "game/world/original_data/objects.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"

namespace nfs::shape21 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape21

namespace nfs::shape22 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// One argument taken and a second one supplied from a literal. Three of the
// seven copies end in the common allocator or in the string copy, which are
// ours; the rest are still the game's own.
template <unsigned Target, unsigned Second>
void* ForwardWithSecond(void* first) {
    return CodeAt<void*(void*, unsigned)>(Target)(first, []() -> unsigned {
        {
            static_assert(Second == 0x008a87a4u);
            return NFS_AT(rdata_008A87A4);
        }
    }());
}

}  // namespace nfs::shape22

NFS_BIND_CODE(0x00724340, nfs::shape22::ForwardWithSecond<0x7242a0u, 0x8a87a4u>);
NFS_DIAGNOSTIC_CODE(0x00724340, nfs::shape22::ForwardWithSecond<0x7242a0u, 0x8a87a4u>);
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

// One bit of a word taken out of a table by the object's own index. The
// original ends on `neg/sbb/neg`, which is how MSVC 7.1 spells a bool.
template <auto Table>
bool NFS_THISCALL BitOfTableWord(void* self, unsigned bit) {
    const unsigned index = At<unsigned>(self, 0x80);
    const unsigned word = reinterpret_cast<const unsigned*>(Table.Address())[index];
    return (word & (1u << bit)) != 0u;
}

}  // namespace nfs::shape24

NFS_BIND_CODE(0x00766030, nfs::shape24::BitOfTableWord<NFS_COPY_LOCATION(rdata_008B5AA0)>);
NFS_DIAGNOSTIC_CODE(0x00766030, nfs::shape24::BitOfTableWord<NFS_COPY_LOCATION(rdata_008B5AA0)>);
namespace nfs::shape25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The list is circular and anchored on the global word itself, so coming back
// to the anchor means the key is not in it.
template <auto Anchor, unsigned Key>
void* FindInGlobalList(unsigned key) {
    const void* const anchor = reinterpret_cast<const void*>(Anchor.Address());
    void* node = *reinterpret_cast<void**>(Anchor.Address());
    while (node != anchor) {
        if (At<unsigned>(node, Key) == key) { return node; }
        node = *reinterpret_cast<void**>(node);
    }
    return nullptr;
}

}  // namespace nfs::shape25

NFS_BIND_CODE(0x00728c60, nfs::shape25::FindInGlobalList<NFS_COPY_LOCATION(bss_009AB24C), 0x8u>);
NFS_DIAGNOSTIC_CODE(0x00728c60, nfs::shape25::FindInGlobalList<NFS_COPY_LOCATION(bss_009AB24C), 0x8u>);
namespace nfs::shape26 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape26

namespace nfs::shape27 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape27
