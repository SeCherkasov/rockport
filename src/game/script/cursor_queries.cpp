#include "game/script/speedscript.h"

#include "core/hook.h"
#include "core/original_data/dead/objects.h"

namespace nfs::script {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(self) + offset);
}
}  // namespace

// 0x00461a70: CurrentEntry.
void* NFS_THISCALL SpeedScript::CurrentEntry(const void* self) {
    const int count = At<int>(self, 0x160);
    if (count <= 0) {
        return nullptr;
    }
    if (count > At<int>(self, 0x154)) {
        return nullptr;
    }
    char* const base = At<char*>(self, 0x15c);
    return base + count * 0xc - 0xc;
}

// 0x00461aa0: EntryAtCursor.
void* NFS_THISCALL SpeedScript::EntryAtCursor(const void* self) {
    const int cursor = At<int>(self, 0x160);
    if (cursor >= At<int>(self, 0x154)) {
        return nullptr;
    }
    return At<char* const>(self, 0x15c) + static_cast<unsigned>(cursor) * 12u;
}

// 0x00461a50: ResolveEntry.
unsigned char* NFS_THISCALL SpeedScript::ResolveEntry(void* self, void* reference) {
    const unsigned record =
        (static_cast<unsigned>(At<unsigned char>(reference, 0x0)) + 1u) *
        0x54u;
    return At<unsigned char*>(self, record) + At<unsigned>(reference, 0x4);
}

// 0x00462040: PeekNextEvent.
void* NFS_THISCALL SpeedScript::PeekNextEvent(void* self) {
    const int cursor = At<int>(self, 0x160);
    void* const event = ::nfs::script::SpeedScript::TakeNextEvent(self);
    At<int>(self, 0x160) = cursor;
    return event;
}

// 0x00462090: TakeArgumentEvent.
void* NFS_THISCALL SpeedScript::TakeArgumentEvent(void* self) {
    const int cursor = At<int>(self, 0x160);
    if (cursor >= At<int>(self, 0x154)) return nullptr;
    char* const entry = At<char*>(self, 0x15c) + cursor * 0xc;
    if (entry == nullptr) return nullptr;
    if (At<unsigned char>(entry, 0x1) != 0) return nullptr;
    At<int>(self, 0x160) = cursor + 1;
    const unsigned kind = At<unsigned char>(entry, 0x0) + 1u;
    return At<char*>(self, kind * 0x54u) + At<unsigned>(entry, 0x4);
}

// 0x004620e0: PeekArgumentEvent.
void* NFS_THISCALL SpeedScript::PeekArgumentEvent(void* self) {
    const int cursor = At<int>(self, 0x160);
    if (cursor >= At<int>(self, 0x154)) {
        At<int>(self, 0x160) = cursor;
        return nullptr;
    }
    char* const entry = At<char*>(self, 0x15c) + cursor * 0xc;
    if (entry == nullptr || At<unsigned char>(entry, 0x1) != 0) {
        At<int>(self, 0x160) = cursor;
        return nullptr;
    }
    At<int>(self, 0x160) = cursor + 1;
    const unsigned kind = At<unsigned char>(entry, 0x0) + 1u;
    void* const answer = At<char*>(self, kind * 0x54u) + At<unsigned>(entry, 0x4);
    At<int>(self, 0x160) = cursor;
    return answer;
}

// 0x00465340: FindCommandArgument.
const char* NFS_THISCALL SpeedScript::FindCommandArgument(void* self, const char* name) {
    At<unsigned>(self, 0x160) = 0u;
    if (::nfs::script::SpeedScript::FindNextCommand(self, name) !=
        nullptr) {
        return ::nfs::script::SpeedScript::ReadArgument(self);
    }
    ::nfs::script::SpeedScript::LogFormat(
        self, reinterpret_cast<const char*>(NFS_AT(rdata_00894474)), name,
        static_cast<unsigned char*>(self) + 0x4);
    return nullptr;
}

}  // namespace nfs::script

NFS_BIND_CODE(0x00461a70, nfs::script::SpeedScript::CurrentEntry);
NFS_DIAGNOSTIC_CODE(0x00461a70, nfs::script::SpeedScript::CurrentEntry);
NFS_BIND_CODE(0x00461aa0, nfs::script::SpeedScript::EntryAtCursor);
NFS_DIAGNOSTIC_CODE(0x00461aa0, nfs::script::SpeedScript::EntryAtCursor);
NFS_BIND_CODE(0x00461a50, nfs::script::SpeedScript::ResolveEntry);
NFS_DIAGNOSTIC_CODE(0x00461a50, nfs::script::SpeedScript::ResolveEntry);
NFS_BIND_CODE(0x00462040, nfs::script::SpeedScript::PeekNextEvent);
NFS_DIAGNOSTIC_CODE(0x00462040, nfs::script::SpeedScript::PeekNextEvent);
NFS_BIND_CODE(0x00462090, nfs::script::SpeedScript::TakeArgumentEvent);
NFS_DIAGNOSTIC_CODE(0x00462090, nfs::script::SpeedScript::TakeArgumentEvent);
NFS_BIND_CODE(0x004620e0, nfs::script::SpeedScript::PeekArgumentEvent);
NFS_DIAGNOSTIC_CODE(0x004620e0, nfs::script::SpeedScript::PeekArgumentEvent);
NFS_BIND_CODE(0x00465340, nfs::script::SpeedScript::FindCommandArgument);
NFS_DIAGNOSTIC_CODE(0x00465340, nfs::script::SpeedScript::FindCommandArgument);
