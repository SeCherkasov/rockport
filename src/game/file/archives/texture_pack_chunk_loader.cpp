#include "game/render/geometry/render_pools.h"
#include "game/render/textures/texturepack.h"
#include "game/file/archives/texture_pack_chunk_loader.h"
#include "game/file/archives/chunk_registration.h"
#include "game/file/archives/texture_pack_header_bindings.h"
#include "game/memory/pools/objpool.h"
#include "game/render/textures/texture_animations.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {

constinit containers::RingLinks TextureTransferRing::head_{};

struct __attribute__((may_alias)) TexturePackLoadArguments {
    void* volatile chunkOrFrames;
};
static_assert(sizeof(TexturePackLoadArguments) == 4);
static_assert(offsetof(TexturePackLoadArguments, chunkOrFrames) == 0);

namespace {

enum class TextureChunkTag : unsigned {
    Container = 0xb3300000u,
    Header = 0xb3310000u,
    Transfer = 0xb3320000u,
    Animations = 0xb0300100u,
};

struct __attribute__((may_alias)) PayloadChunk {
    TexturePackChunkPrefix header;
    unsigned char unk_08[4];
    unsigned volatile bodyOffset;
};

struct __attribute__((may_alias)) AnimationChunk {
    PayloadChunk payload;
    int volatile create;
    render::TextureAnimationPackState* volatile pack;
    int volatile accepted;
};

struct __attribute__((may_alias)) TransferNode {
    containers::RingLinks links;
    unsigned char unk_08[4];
    unsigned volatile key;
    int volatile state;
    TexturePackChunkPrefix* volatile followingBlock;
};

struct __attribute__((may_alias)) BindingRange {
    unsigned char unk_00[0x1c];
    unsigned volatile bytes;
};

struct __attribute__((may_alias)) DescribedPack {
    unsigned char unk_00[0x60];
    unsigned volatile key;
    unsigned char unk_64[0x0c];
    BindingRange* volatile binding;
};

struct __attribute__((may_alias)) AnimationFrameHeader {
    unsigned char unk_00[0x0c];
    unsigned volatile bytes;
};

static_assert(offsetof(PayloadChunk, bodyOffset) == 0x0c);
static_assert(offsetof(AnimationChunk, create) == 0x10);
static_assert(offsetof(AnimationChunk, pack) == 0x14);
static_assert(offsetof(AnimationChunk, accepted) == 0x18);
static_assert(sizeof(TransferNode) == 0x18);
static_assert(offsetof(TransferNode, links) == 0);
static_assert(offsetof(TransferNode, key) == 0x0c);
static_assert(offsetof(TransferNode, state) == 0x10);
static_assert(offsetof(TransferNode, followingBlock) == 0x14);
static_assert(offsetof(BindingRange, bytes) == 0x1c);
static_assert(offsetof(DescribedPack, key) == 0x60);
static_assert(offsetof(DescribedPack, binding) == 0x70);
static_assert(offsetof(AnimationFrameHeader, bytes) == 0x0c);

template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

unsigned ImageAddress(const void* pointer) {
    return reinterpret_cast<unsigned>(pointer);
}

unsigned PayloadAddress(PayloadChunk& chunk) {
    const unsigned offset = chunk.bodyOffset;
    return ImageAddress(&chunk) + offset + 0x10u;
}

containers::RingLinks* NFS_THISCALL __attribute__((force_align_arg_pointer,
                                                no_icf, optimize("no-optimize-sibling-calls")))
ReleaseTransferRing(containers::RingLinks* ring) {
    return ring->ClearRuntimeNodes();
}

void ReleasePendingTransfers() {
    ReleaseTransferRing(&TextureTransferRing::Head());
}

int InitializePendingTransfers() {
    auto& head = TextureTransferRing::Head();
    auto& links = static_cast<volatile containers::RingLinks&>(head);
    links.next = &head;
    links.previous = &head;
    return runtime::ExitRegistry::RegisterAtExit(&ReleasePendingTransfers);
}

void AppendTransfer(PayloadChunk& chunk) {
    const unsigned body = PayloadAddress(chunk);
    const unsigned bytes = reinterpret_cast<TexturePackChunkPrefix*>(body)->payloadBytes;
    auto* const node = reinterpret_cast<TransferNode*>(ImageAddress(&chunk) + 0x10u);
    const int state = node->state;
    auto* const limit = reinterpret_cast<TexturePackChunkPrefix*>(body + bytes + 8u);
    if (state == 0) node->state = 1;
    node->followingBlock = limit;

    auto& head = TextureTransferRing::Head();
    auto& headLinks = static_cast<volatile containers::RingLinks&>(head);
    auto& nodeLinks = static_cast<volatile containers::RingLinks&>(node->links);
    auto* const tail = static_cast<containers::RingLinks*>(headLinks.previous);
    static_cast<volatile containers::RingLinks*>(tail)->next = &node->links;
    headLinks.previous = &node->links;
    nodeLinks.previous = tail;
    nodeLinks.next = &head;
}

DescribedPack* DescribeAndPublish(TexturePackChunkPrefix* chunk) {
    auto* const described = reinterpret_cast<DescribedPack*>(
        TexturePackHeaderBindings::Load(chunk));
    BindingRange* const binding = described->binding;
    Global<BindingRange*>(NFS_AT(bss_00916048)) = binding;
    return described;
}

void BindMatchingTransfer(DescribedPack* described) {
    auto& head = TextureTransferRing::Head();
    auto& headLinks = static_cast<volatile containers::RingLinks&>(head);
    auto* cursor = static_cast<containers::RingLinks*>(headLinks.next);
    if (cursor == &head) return;

    // A nonempty transfer ring still reads +0x60 when no header was described.
    const unsigned key = Global<unsigned>(
        ImageAddress(described) + offsetof(DescribedPack, key));
    while (cursor != &head) {
        auto* const node = reinterpret_cast<TransferNode*>(cursor);
        auto& links = static_cast<volatile containers::RingLinks&>(*cursor);
        if (node->key == key) {
            BindingRange* const binding = described->binding;
            TexturePackChunkPrefix* const block = node->followingBlock;
            const unsigned bytes = block->payloadBytes;
            const unsigned base = ImageAddress(block);
            const unsigned aligned = (base + 0x87u) & 0xffffff80u;
            const unsigned remaining = bytes - aligned + base + 8u;

            render::TexturePack::RelocateBindings(
                reinterpret_cast<render::TexturePack*>(binding), aligned, 0, remaining);
            binding->bytes = remaining;

            void* const next = links.next;
            void* const previous = links.previous;
            static_cast<volatile containers::RingLinks*>(previous)->next = next;
            static_cast<volatile containers::RingLinks*>(next)->previous = previous;
            return;
        }
        cursor = static_cast<containers::RingLinks*>(links.next);
    }
}

void LoadContainer(TexturePackChunkPrefix& chunk) {
    const unsigned bytes = chunk.payloadBytes;
    unsigned address = ImageAddress(&chunk) + 8u;
    const unsigned end = address + bytes;
    DescribedPack* described = nullptr;
    while (address != end) {
        auto* const child = reinterpret_cast<TexturePackChunkPrefix*>(address);
        const auto tag = static_cast<TextureChunkTag>(child->tag);
        if (tag == TextureChunkTag::Header) {
            described = DescribeAndPublish(child);
        } else if (tag == TextureChunkTag::Transfer) {
            AppendTransfer(*reinterpret_cast<PayloadChunk*>(child));
        }
        // Description and embedded ring writes can alias this size word.
        const unsigned childBytes = child->payloadBytes;
        address += childBytes + 8u;
    }
    BindMatchingTransfer(described);
}

void LoadAnimations(AnimationChunk& chunk, TexturePackLoadArguments& arguments) {
    const unsigned body = PayloadAddress(chunk.payload);
    const unsigned span = reinterpret_cast<TexturePackChunkPrefix*>(body)->payloadBytes;
    if (chunk.create != 1) {
        chunk.pack = nullptr;
        chunk.accepted = 1;
        return;
    }

    // Native 0x00507C7A overwrites the caller's incoming argument cell.
    arguments.chunkOrFrames = reinterpret_cast<void*>(body + span + 0x10u);
    const unsigned recordCount = span / sizeof(render::TextureAnimationRecord);
    auto* const pool = Global<memory::ObjPool*>(::nfs::render::kTexturePackPool.Address());
    const unsigned frameCount = reinterpret_cast<AnimationFrameHeader*>(body + span)->bytes >> 4;
    void* const cell = pool->TakeFree();
    if (cell != nullptr) {
        // The allocator can replace that physical cell. Read it before the
        // freshly published binding (0x00507CA7, then 0x00507CAB).
        auto* const frames =
            static_cast<render::TextureAnimationFrame*>(arguments.chunkOrFrames);
        BindingRange* const binding = Global<BindingRange*>(NFS_AT(bss_00916048));
        auto* const built = render::TextureAnimations::ConstructPack(
            static_cast<render::TextureAnimationPackState*>(cell),
            reinterpret_cast<render::TextureAnimationTextureRegistry*>(binding),
            reinterpret_cast<render::TextureAnimationRecord*>(body + 8u), frames,
            __builtin_bit_cast(int, recordCount), frameCount);
        chunk.pack = built;
        render::TextureAnimations::InitializePack(built);
    } else {
        chunk.pack = nullptr;
        render::TextureAnimations::InitializePack(nullptr);
    }
    chunk.accepted = 1;
}

void UnloadContainerHeaders(TexturePackChunkPrefix& chunk) {
    const unsigned bytes = chunk.payloadBytes;
    unsigned address = ImageAddress(&chunk) + 8u;
    const unsigned end = address + bytes;
    while (address != end) {
        auto* const child = reinterpret_cast<TexturePackChunkPrefix*>(address);
        if (static_cast<TextureChunkTag>(child->tag) == TextureChunkTag::Header) {
            TexturePackHeaderBindings::Unload(child);
            Global<BindingRange*>(NFS_AT(bss_00916048)) = nullptr;
        }
        // The provider and publication can alias the current size word.
        const unsigned childBytes = child->payloadBytes;
        address += childBytes + 8u;
    }
}

void ReleaseAnimationPack(AnimationChunk& chunk) {
    if (chunk.create != 1) return;
    render::TextureAnimationPackState* const pack = chunk.pack;
    if (pack == nullptr) return;

    render::TextureAnimations::DestroyPack(*pack);
    // Native 0x00507D82 reads the pool after destruction, while retaining pack.
    auto* const pool = Global<memory::ObjPool*>(::nfs::render::kTexturePackPool.Address());
    pool->ReleaseObject(pack);
}

}  // namespace

// 502C10 reads this view without the volatile link accesses of the loader.
void* TextureTransferRing::Find(unsigned key) {
    auto& head = Head();
    auto* cursor = static_cast<containers::RingLinks*>(head.next);
    while (cursor != &head) {
        auto* const bytes = reinterpret_cast<const unsigned char*>(cursor);
        if (*reinterpret_cast<const unsigned*>(bytes + offsetof(TransferNode, key)) == key)
            return cursor;
        cursor = static_cast<containers::RingLinks*>(cursor->next);
    }
    return nullptr;
}

int TexturePackChunkLoader::Load(TexturePackChunkPrefix* chunk) {
    TexturePackLoadArguments arguments{chunk};
    return LoadBorrowed(arguments);
}

int TexturePackChunkLoader::LoadBorrowed(TexturePackLoadArguments& arguments) {
    auto* const chunk = static_cast<TexturePackChunkPrefix*>(arguments.chunkOrFrames);
    const auto tag = static_cast<TextureChunkTag>(chunk->tag);
    switch (tag) {
    case TextureChunkTag::Container:
        LoadContainer(*chunk);
        return 1;
    case TextureChunkTag::Transfer:
        VramChunkRegistry::Load(chunk);
        return 1;
    case TextureChunkTag::Animations:
        LoadAnimations(*reinterpret_cast<AnimationChunk*>(chunk), arguments);
        return 1;
    default:
        return 0;
    }
}

int TexturePackChunkLoader::Unload(TexturePackChunkPrefix* chunk) {
    const auto tag = static_cast<TextureChunkTag>(chunk->tag);
    switch (tag) {
    case TextureChunkTag::Container:
        UnloadContainerHeaders(*chunk);
        return 1;
    case TextureChunkTag::Transfer:
        return 1;
    case TextureChunkTag::Animations:
        ReleaseAnimationPack(*reinterpret_cast<AnimationChunk*>(chunk));
        return 1;
    default:
        return 0;
    }
}

}  // namespace nfs::file

NFS_BIND_CODE(0x00502c10, nfs::file::TextureTransferRing::Find);
NFS_DIAGNOSTIC_CODE(0x00502c10, nfs::file::TextureTransferRing::Find);
NFS_BIND_CODE(0x00508180, nfs::file::ReleaseTransferRing);
NFS_DIAGNOSTIC_CODE(0x00508180, nfs::file::ReleaseTransferRing);
NFS_BIND_CODE(0x00886280, nfs::file::InitializePendingTransfers);
NFS_DIAGNOSTIC_CODE(0x00886280, nfs::file::InitializePendingTransfers);
