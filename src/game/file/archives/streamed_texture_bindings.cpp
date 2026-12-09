#include "game/file/archives/archive_resource_storage.h"
#include "game/render/textures/texturepack.h"
#include "game/file/archives/stream_pack_loader_state.h"
#include "platform/debug_break.h"
#include "game/file/archives/streamed_texture_bindings.h"
#include "game/file/archives/chunk_registration.h"
#include "game/file/archives/stream_pack_registry.h"
#include "game/file/legacy/streampack.h"
#include "game/render/textures/replacement_texture_tables.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::render {
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);
void NFS_THISCALL UnAssignTextureData_4fcea0(void* self, int start, int length);
}
namespace nfs::file {
namespace {

struct __attribute__((may_alias)) PackTextureHeader {
    unsigned char unk_00[0x70];
    void* registry;
};
struct __attribute__((may_alias)) TextureRecord {
    unsigned char unk_00[0x30];
    unsigned start;
    unsigned second_offset;
    unsigned first_length;
    unsigned second_length;
    unsigned char unk_40[0x13];
    unsigned char refreshed;
    unsigned char unk_54[0x14];
    void* owner;
};
static_assert(offsetof(PackTextureHeader, registry) == 0x70);
static_assert(offsetof(TextureRecord, start) == 0x30);
static_assert(offsetof(TextureRecord, second_offset) == 0x34);
static_assert(offsetof(TextureRecord, first_length) == 0x38);
static_assert(offsetof(TextureRecord, second_length) == 0x3c);
static_assert(offsetof(TextureRecord, refreshed) == 0x53);
static_assert(offsetof(TextureRecord, owner) == 0x68);

struct TextureSpanRange {
    unsigned start;
    unsigned length;
};

struct StreamedSpan {
    void* registry;
    TextureRecord* record;
    unsigned base;

    static StreamedSpan Locate(unsigned offset, void* holder, void* owner) {
        auto* const pack = static_cast<StreamPackPrefix*>(owner);
        auto* const header = static_cast<PackTextureHeader*>(pack->texture_header);
        void* const registry = header->registry;
        // Native field_0C is an image address. Keep unsigned wrapping address
        // arithmetic, including the record prefix before the payload.
        const unsigned base = static_cast<StreamEntryPrefix*>(holder)->field_0C + offset;
        return {registry, reinterpret_cast<TextureRecord*>(base - 0x9cu), base};
    }

    TextureSpanRange Range() const {
        const unsigned second = record->second_offset;
        const unsigned start = record->start;
        const unsigned length = second == 0xffffffffu ? record->first_length
                                                      : record->second_length + second - start;
        return {start, length};
    }
};

void* DefaultRecord() {
    void* value;
    __builtin_memcpy(&value, reinterpret_cast<void*>(NFS_ADDR(::nfs::file::DefaultTextureEntrySlot())), 4);
    return value;
}
void* ReadyOrCurrent(void* current, unsigned key, void* owner) {
    void* const ready = TextureRecordRegistry::FindReady(owner, key);
    if (ready == nullptr) return current;
    static_cast<TextureRecord*>(ready)->refreshed = 1;
    return ready;
}
void* AcquireRequired(unsigned key) {
    void* const acquired = ::nfs::render::GetTextureInfo_503400(key, 0, 0);
    if (acquired != nullptr) return acquired;
    // The saved fallback survives a returning breakpoint handler, matching
    // the native ESI value rather than reloading a possibly changed global.
    void* const fallback = DefaultRecord();
    if (fallback == nullptr) ::nfs::platform::BreakIntoDebugger();
    return fallback;
}
}  // namespace

// Native cdecl entry: accept the original four-byte stack boundary.
__attribute__((force_align_arg_pointer))
unsigned StreamedTextureBindings::BindSpan(unsigned offset, void* holder, void* owner) {
    const StreamedSpan span = StreamedSpan::Locate(offset, holder, owner);
    TextureRecordRegistry::Bind(span.registry, span.record, span.base - 0x20u, nullptr);
    // Binding may invoke callbacks: calculate the range from fresh fields.
    const TextureSpanRange range = span.Range();
    return render::TexturePack::RelocateBindings(
        static_cast<render::TexturePack*>(span.registry), offset, range.start, range.length);
}

// Native cdecl entry: accept the original four-byte stack boundary.
__attribute__((force_align_arg_pointer))
void StreamedTextureBindings::ReleaseSpan(unsigned offset, void* holder, void* owner) {
    const StreamedSpan span = StreamedSpan::Locate(offset, holder, owner);
    const unsigned start = span.record->start;
    const unsigned second = span.record->second_offset;
    const unsigned end = second == 0xffffffffu ? span.record->first_length + start
                                              : span.record->second_length + second;
    ::nfs::render::ReplacementTextureTables::Invalidate(reinterpret_cast<unsigned>(span.record));
    ::nfs::render::UnAssignTextureData_4fcea0(span.registry,
                                                static_cast<int>(start),
                                                static_cast<int>(end - start));
    // Resolve the table after the range callback, then clear the backpointer
    // and presence through their existing owner. Unbind reloads the entry key
    // after lookup and clears the special default registration as retail does.
    TextureRecordRegistry::Unbind(span.registry, span.record, 0, nullptr);
}

// Native cdecl entry: accept the original four-byte stack boundary.
__attribute__((force_align_arg_pointer))
int StreamedTextureBindings::WaitForPack(const void* name) {
    StreamPackRegistry::WaitForName(StreamPackLoaderState::Texture(),
                                    static_cast<const char*>(name));
    return 0;
}
// Native cdecl entry: accept the original four-byte stack boundary.
__attribute__((force_align_arg_pointer))
int StreamedTextureBindings::HasPack(const char* name) {
    return StreamPackRegistry::FindByNameThenPromote(
               StreamPackLoaderState::Texture(), name) != nullptr ? 1 : 0;
}

void* StreamedTextureBindings::RefreshRequired(
    void* current, unsigned key, void* owner, unsigned char loading) {
    return loading != 0 ? ResolveDefault(current, key, owner)
                        : ReplaceStale(current, key, owner);
}
void* StreamedTextureBindings::RefreshOptional(
    void* current, unsigned key, void* owner, unsigned char loading) {
    if (loading != 0) {
        if (current != nullptr) return current;
        return ReadyOrCurrent(current, key, owner);
    }
    if (current == nullptr || static_cast<TextureRecord*>(current)->owner != owner)
        return current;
    if (TextureRecordRegistry::FindReady(owner, key) != nullptr) return current;
    return ::nfs::render::GetTextureInfo_503400(key, 0, 0);
}
void* StreamedTextureBindings::ResolveDefault(void* current, unsigned key, void* owner) {
    if (current != DefaultRecord()) return current;
    return ReadyOrCurrent(current, key, owner);
}
void* StreamedTextureBindings::ReplaceStale(void* current, unsigned key, void* owner) {
    if (static_cast<TextureRecord*>(current)->owner != owner) return current;
    if (TextureRecordRegistry::FindReady(owner, key) != nullptr) return current;
    return AcquireRequired(key);
}
}  // namespace nfs::file

NFS_BIND_CODE(0x00503240, nfs::file::StreamedTextureBindings::BindSpan);
NFS_DIAGNOSTIC_CODE(0x00503240, nfs::file::StreamedTextureBindings::BindSpan);
NFS_BIND_CODE(0x005032b0, nfs::file::StreamedTextureBindings::ReleaseSpan);
NFS_DIAGNOSTIC_CODE(0x005032b0, nfs::file::StreamedTextureBindings::ReleaseSpan);
NFS_BIND_CODE(0x00503380, nfs::file::StreamedTextureBindings::WaitForPack);
NFS_DIAGNOSTIC_CODE(0x00503380, nfs::file::StreamedTextureBindings::WaitForPack);
NFS_BIND_CODE(0x005033e0, nfs::file::StreamedTextureBindings::HasPack);
NFS_DIAGNOSTIC_CODE(0x005033e0, nfs::file::StreamedTextureBindings::HasPack);
NFS_BIND_CODE(0x00503530, nfs::file::StreamedTextureBindings::RefreshRequired);
NFS_DIAGNOSTIC_CODE(0x00503530, nfs::file::StreamedTextureBindings::RefreshRequired);
NFS_BIND_CODE(0x005035a0, nfs::file::StreamedTextureBindings::RefreshOptional);
NFS_DIAGNOSTIC_CODE(0x005035a0, nfs::file::StreamedTextureBindings::RefreshOptional);
NFS_BIND_CODE(0x00504bc0, nfs::file::StreamedTextureBindings::ResolveDefault);
NFS_DIAGNOSTIC_CODE(0x00504bc0, nfs::file::StreamedTextureBindings::ResolveDefault);
NFS_BIND_CODE(0x00504c00, nfs::file::StreamedTextureBindings::ReplaceStale);
NFS_DIAGNOSTIC_CODE(0x00504c00, nfs::file::StreamedTextureBindings::ReplaceStale);
