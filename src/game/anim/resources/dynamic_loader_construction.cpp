#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/resources/dynamic_loader.h"
#include "game/anim/resources/symbol_registries.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
using RawWord = unsigned __attribute__((may_alias));
using Allocate = void*(unsigned, const char*);
using Construct = void(unsigned, void*, unsigned);

bool IsRenderMethod(const char* name) {
    const auto* const expected = reinterpret_cast<const volatile unsigned char*>(NFS_AT(rdata_00895FCC));
    const auto* const actual = reinterpret_cast<const volatile unsigned char*>(name);
    for (unsigned i = 0; i < 13; ++i) {
        const unsigned char letter = expected[i];
        if (letter != actual[i]) return false;
    }
    return true;
}
const char* Name(const volatile unsigned* symbol) { return reinterpret_cast<const char*>(symbol[1]); }
unsigned FindConstructor(const char* name, unsigned char* found) {
    return AnimationSymbolTables::ObjectRegistry().first.Find(name, found);
}
unsigned FindDestructor(const char* name, unsigned char* found) {
    return AnimationSymbolTables::ObjectRegistry().second.Find(name, found);
}
}  // namespace

void DynamicAnimationLoader::RunConstructors() {
    void* const held = image;
    const int count = held != nullptr
        ? static_cast<int>(*reinterpret_cast<const volatile RawWord*>(reinterpret_cast<unsigned>(held) + 0x10u)) : 0;
    volatile unsigned symbol[4];
    unsigned char found;
    unsigned wanted = 0;
    for (int index = 0; index < count; ++index) {
        ReadSymbol(const_cast<unsigned*>(symbol), index);
        if (*reinterpret_cast<const volatile unsigned char*>(symbol + 3) == 0) continue;
        const unsigned entry = FindConstructor(Name(symbol), &found);
        if (found != 0 && entry != 0) ++wanted;
    }
    if (static_cast<int>(wanted) <= 0) {
        destructorCount = wanted;
        return;
    }
    auto* const allocate = ::nfs::anim::ReadAnimationAllocator<Allocate, true>();
    destructors = static_cast<DynamicDestructor*>(allocate(wanted * 8u,
        reinterpret_cast<const char*>(NFS_AT(rdata_00895FDC))));
    unsigned made = 0;
    for (int index = 0; index < count; ++index) {
        ReadSymbol(const_cast<unsigned*>(symbol), index);
        if (*reinterpret_cast<const volatile unsigned char*>(symbol + 3) == 0) continue;
        const char* const name = Name(symbol);
        if (IsRenderMethod(name)) continue;
        const unsigned entry = FindConstructor(name, &found);
        if (found == 0 || entry == 0) continue;
        unsigned char known;
        const unsigned undo = FindDestructor(Name(symbol), &known);
        const unsigned char destructorKnown = known;
        const unsigned first = symbol[0];
        const unsigned third = symbol[2];
        const unsigned kept = destructorKnown != 0 ? undo : 0;
        reinterpret_cast<Construct*>(entry)(third, this, first);
        auto* const functionSlot = reinterpret_cast<DynamicDestructor*>(
            reinterpret_cast<unsigned>(destructors) + made * 8u);
        functionSlot->destroy = reinterpret_cast<DestroySymbol*>(kept);
        auto* const argumentSlot = reinterpret_cast<DynamicDestructor*>(
            reinterpret_cast<unsigned>(destructors) + made * 8u);
        argumentSlot->argument = third;
        ++made;
    }
    destructorCount = made;
}
}  // namespace nfs::anim
