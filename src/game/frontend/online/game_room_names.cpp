#include "game/frontend/online/game_room_members_detail.h"
#include "game/net/sessions/session_record_lookup.h"
#include "core/fill.h"
namespace nfs::frontend {
void* BuildRecordSummary_513bc0(void*, void*);
void* SingletonAt9b4c08();
void* NFS_THISCALL SlotAt1c_78bcc0(void*);
unsigned FindOrFallback(unsigned);
}
namespace nfs::str { int Compare(const char*, const char*); char* Copy(char*, const char*); }
namespace nfs::sweep13 { void* GetSingleton_79bac0(); }
namespace nfs::sweep04 { void* GetSingleton_79a9e0(); }
namespace nfs::namedentry { int NFS_THISCALL AddNamedEntry_79d830(void*, const char*); }
namespace nfs::frontend {
namespace {
using namespace game_room_members;
using ReportFn = void(void*, const void*, int, unsigned, ...);
using AnnounceFn = void(void*, const void*, int, unsigned, int, int, unsigned, ...);
using ClassifyFn = unsigned char NFS_THISCALL(void*, void*);
using SendFn = int(void*, void*, int, int, int);

// Native 513BC0 produces 159 DWORDs; the caller owns a separate full copy.
struct alignas(8) ParticipantSummary {
    unsigned words[159];
    void Read(const char* name) {
        alignas(8) unsigned produced[159];
        void* const record = ::nfs::net::SessionRecordLookup::FindByKey(
            SingletonAt9b4c08(), name);
        void* const result = BuildRecordSummary_513bc0(produced, record);
        CopyWords(words, result, 159);
    }
    unsigned Rejected() { return At<unsigned>(words, 0x34); }
    unsigned CanJoin() { return At<unsigned>(words, 0x3c); }
    char* Name() { return reinterpret_cast<char*>(words) + 0x5c; }
};
struct RememberedNames {
    static constexpr int capacity = 32;
    char* Slot(int index) const { return Global<char*>(NFS_AT_INT(bss_0091C1AC) + index * 4u); }
    volatile unsigned char& Pending(int index) const { return Global<unsigned char>(NFS_AT_INT(bss_0091C22C) + index); }
    volatile int& Count() const { return Global<int>(NFS_AT_INT(bss_0091C1A8)); }
    bool ShouldSend() const { return Global<unsigned>(NFS_AT_INT(bss_0091C37C)) == 0; }
};
void SendParticipant(char* name) {
    void* const owner = SingletonAt9b4c08();
    CodeAt<SendFn>(0x00838360u)(At<void*>(owner, 0xf8), name, 2, 0, 0);
}
} // namespace

void OnlineGameRoomScreen::AnnounceRoomName() {
    if (Global<unsigned char>(NFS_AT_INT(bss_0091CA85)) != 0) {
        void* const record = At<void*>(MessageHub(), 0);
        if (record != nullptr && At<unsigned char>(record, 0x524c) != 0) return;
    }
    auto& announced = Global<unsigned char>(NFS_AT_INT(data_008F32FC));
    if (announced != 0) return;
    announced = 1;
    const char* const package = static_cast<volatile OnlineGameRoomScreen*>(this)->base.packageName;
    const unsigned text = FindOrFallback(0x4b5c9721u);
    CodeAt<AnnounceFn>(0x00598970u)(const_cast<char*>(package), EmptyText(), 1,
        0x417b2601u, static_cast<int>(0xd828e52cu), static_cast<int>(0xd828e52cu), text);
}

void OnlineGameRoomScreen::RememberParticipantName(const char* text) {
    const bool substituted = text == nullptr;
    if (substituted) text = reinterpret_cast<const char*>(NFS_AT_INT(bss_0091C39C));
    ParticipantSummary summary;
    summary.Read(text);
    if (summary.Rejected() != 0) {
        const char* const package = static_cast<volatile OnlineGameRoomScreen*>(this)->base.packageName;
        CodeAt<ReportFn>(0x005985c0u)(const_cast<char*>(package), EmptyText(), 1, 0xa424c082u, text);
        return;
    }
    RememberedNames names;
    bool present = false;
    for (int index = 0; index < RememberedNames::capacity; ++index) {
        if (str::Compare(names.Slot(index), text) == 0) {
            if (substituted) names.Pending(index) = names.ShouldSend() ? 1 : 0;
            present = true;
            break;
        }
    }
    const int used = names.Count();
    if (used < RememberedNames::capacity && !present) {
        char* const destination = names.Slot(used);
        names.Count() = used + 1;
        str::Copy(destination, text);
        const bool pending = names.ShouldSend();
        names.Pending(names.Count() - 1) = pending ? 1 : 0;
    }
}

void OnlineGameRoomScreen::FlushParticipantNames() {
    if ((At<unsigned>(Settings(), 0x12c) & 0x40u) != 0) return;
    RememberedNames names;
    for (int index = 0; index < names.Count(); ++index) {
        if (names.Pending(index) == 0) continue;
        ParticipantSummary summary;
        summary.Read(names.Slot(index));
        char* const carriedName = summary.Name();
        if (CodeAt<ClassifyFn>(0x0079bca0u)(sweep13::GetSingleton_79bac0(), carriedName) == 1) {
            SendParticipant(carriedName);
            names.Pending(index) = 0;
            continue;
        }
        if (summary.CanJoin() == 0) continue;
        if (SlotAt1c_78bcc0(sweep13::GetSingleton_79bac0()) == nullptr) continue;
        SendParticipant(carriedName);
        namedentry::AddNamedEntry_79d830(sweep04::GetSingleton_79a9e0(), carriedName);
        names.Pending(index) = 0;
        RememberParticipantName(carriedName);
        const unsigned text = FindOrFallback(0x635cb250u);
        CodeAt<AnnounceFn>(0x00598970u)(nullptr, EmptyText(), 1, 0x417b2601u, -1, -1, text, carriedName);
    }
}
} // namespace nfs::frontend
