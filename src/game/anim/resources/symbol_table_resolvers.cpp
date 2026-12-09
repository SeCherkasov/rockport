#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/resources/symbol_table.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
AnimationSymbolResolver* AnimationSymbolTable::RegisterResolver(ResolveAnimationSymbol* resolve) {
    const volatile unsigned word = reinterpret_cast<unsigned>(resolve);
    return RegisterResolverArgument(&word);
}

AnimationSymbolResolver* AnimationSymbolTable::RegisterResolverArgument(const volatile unsigned* word) {
    using Allocate = void*(unsigned, unsigned);
    auto* const allocate = ::nfs::anim::ReadAnimationAllocator<Allocate, true>();
    auto* const node = static_cast<AnimationSymbolResolver*>(allocate(0xc, 0));
    node->resolve = reinterpret_cast<ResolveAnimationSymbol*>(*word);
    node->next = resolvers;
    node->previous = nullptr;
    AnimationSymbolResolver* const head = resolvers;
    if (head != nullptr) head->previous = node;
    resolvers = node;
    return node;
}

void AnimationSymbolTable::UnregisterResolver(ResolveAnimationSymbol* resolve) {
    const volatile unsigned word = reinterpret_cast<unsigned>(resolve);
    UnregisterResolverArgument(&word);
}

void AnimationSymbolTable::UnregisterResolverArgument(const volatile unsigned* word) {
    AnimationSymbolResolver* node = resolvers;
    if (node == nullptr) return;
    auto* const resolve = reinterpret_cast<ResolveAnimationSymbol*>(*word);
    while (node->resolve != resolve) {
        node = node->next;
        if (node == nullptr) return;
    }
    AnimationSymbolResolver* const previous = node->previous;
    if (previous != nullptr) previous->next = node->next;
    else resolvers = node->next;
    AnimationSymbolResolver* const next = node->next;
    if (next != nullptr) next->previous = node->previous;
    using Release = void(void*, unsigned);
    auto* const release = ::nfs::anim::ReadAnimationReleaser<Release, true>();
    release(node, 0xc);
}
}  // namespace nfs::anim
