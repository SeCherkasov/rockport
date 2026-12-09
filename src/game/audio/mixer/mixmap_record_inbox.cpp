#include "game/audio/mixer/mixmap_record_inbox.h"
#include "game/audio/mixer/mixmap_publication_storage.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& At(unsigned base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(base + offset);
}
unsigned PendingMark() { return At<unsigned>(NFS_AT(bss_0091429C)); }
unsigned PendingWord() { return At<unsigned>(NFS_AT(bss_009142A0)); }
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }

class RecordSnapshot {
public:
    explicit RecordSnapshot(MixMapInboxRecord* record)
        : record_(reinterpret_cast<unsigned>(record)) {}
    void ResetHeaderAndPayload() const {
        At<unsigned>(record_, 0x14) = 0;
        At<unsigned char>(record_, 4) = 0;
        At<unsigned>(record_) = 0;
        for (unsigned index = 0; index != 32; ++index)
            At<unsigned>(record_, 0x18 + index * 4u) = 0;
    }
    bool HasPendingRecord() const { return Signed(PendingMark()) > 0; }
    void ClearAvailability() const { At<unsigned char>(record_, 4) = 0; }
    void ReadPendingRecord() const {
        At<unsigned char>(record_, 4) = 1;
        At<unsigned>(record_, 0x14) = PendingWord();
        const auto& source = MixMapPublication();
        At<unsigned>(record_, 0x10) = reinterpret_cast<unsigned>(source.header.field_00);
        // Preserve the native DWORD load/store order, including aliasing.
        using SnapshotWord [[gnu::may_alias]] = uint32_t;
        const auto* const bytes = reinterpret_cast<const volatile unsigned char*>(&source);
        for (unsigned index = 0; index != MixMapPublicationStorage::kSnapshotWordCount; ++index) {
            const auto* const wordAt = reinterpret_cast<const volatile SnapshotWord*>(
                bytes + MixMapPublicationStorage::kSnapshotOffset + index * sizeof(SnapshotWord));
            const unsigned word = *wordAt;
            At<unsigned>(record_, 0x18 + index * 4u) = word;
        }
    }
    void AcknowledgeCapture() const {
        At<unsigned>(record_) = NFS_AT(bss_00914298);
        At<unsigned>(NFS_AT(bss_00914298)) = 0;
        At<unsigned>(record_, 8) = 0;
        At<unsigned char>(record_, 0xc) = 1;
    }
private:
    const unsigned record_;
};

class PendingLowWord {
public:
    PendingLowWord() : pending_(PendingWord()), published_(PendingMark()) {}
    unsigned Publish() const {
        unsigned row;
        if (!FindRoutedRow(row)) return (published_ >> 8) & 0xfu;
        unsigned words = At<unsigned>(row, 0xc);
        const unsigned total = At<unsigned>(words) & 0xfu;
        words += 4u;
        const unsigned wanted = (pending_ >> 16) & 0xfu;
        for (unsigned index = 0; index < total; ++index, words += 4u) {
            const unsigned kind = At<unsigned char>(words, 2) & 0xfu;
            if (kind == wanted) {
                const unsigned old = At<unsigned>(words);
                At<unsigned>(words) = (old & 0xffff0000u) | (pending_ & 0xffffu);
                return words;
            }
        }
        return words;
    }
private:
    bool FindRoutedRow(unsigned& row) const {
        const unsigned slot = (published_ >> 16) & 0xfu;
        const unsigned entry = (published_ >> 8) & 0xfu;
        const unsigned root = At<unsigned>(NFS_AT(bss_00911FA8));
        const unsigned owner = At<unsigned>(root, 0x84);
        const unsigned table = At<unsigned>(owner, 0x28);
        if (At<unsigned>(table, 4u + slot * 4u) == 0) return false;
        const unsigned lists = At<unsigned>(table, 0x5c);
        const unsigned list = At<unsigned>(lists, slot * 4u);
        if (list == 0) return false;
        if (At<unsigned>(list, 0x44) == 0) return false;
        const unsigned inner = At<unsigned>(list, 0x5c);
        if (Signed(At<unsigned>(inner, 0x58)) < static_cast<int>(entry + 1u)) return false;
        const unsigned rows = At<unsigned>(inner, 0x10);
        // A resolved null row is not a native rejection case: its +0xc
        // access is kept rather than inventing an additional pointer check.
        row = At<unsigned>(rows, entry * 8u);
        return true;
    }
    const unsigned pending_;
    const unsigned published_;
};
} // namespace

MixMapInboxRecord* NFS_THISCALL MixMapRecordInbox::Initialize(MixMapInboxRecord* record) {
    At<unsigned>(NFS_AT(bss_0091429C)) = 0;
    At<unsigned>(NFS_AT(bss_00914298)) = 0;
    At<unsigned>(NFS_AT(bss_0091436C)) = reinterpret_cast<unsigned>(record);
    RecordSnapshot(record).ResetHeaderAndPayload();
    return record;
}
MixMapInboxRecord* NFS_THISCALL MixMapRecordInbox::Capture(MixMapInboxRecord* record) {
    RecordSnapshot snapshot(record);
    if (!snapshot.HasPendingRecord()) {
        snapshot.ClearAvailability();
        return record;
    }
    snapshot.ReadPendingRecord();
    snapshot.AcknowledgeCapture();
    return record;
}
unsigned MixMapRecordInbox::ApplyLowWord() { return PendingLowWord().Publish(); }
unsigned MixMapRecordInbox::ResetPublication() {
    At<unsigned>(NFS_AT(bss_00914360)) = 0;
    At<unsigned>(NFS_AT(bss_0091429C)) = 0;
    return 0;
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004e1e20, nfs::audio::MixMapRecordInbox::Initialize);
NFS_DIAGNOSTIC_CODE(0x004e1e20, nfs::audio::MixMapRecordInbox::Initialize);
NFS_BIND_CODE(0x004e1e60, nfs::audio::MixMapRecordInbox::Capture);
NFS_DIAGNOSTIC_CODE(0x004e1e60, nfs::audio::MixMapRecordInbox::Capture);
NFS_BIND_CODE(0x004e1eb0, nfs::audio::MixMapRecordInbox::ApplyLowWord);
NFS_DIAGNOSTIC_CODE(0x004e1eb0, nfs::audio::MixMapRecordInbox::ApplyLowWord);
NFS_BIND_CODE(0x004e1f60, nfs::audio::MixMapRecordInbox::ResetPublication);
NFS_DIAGNOSTIC_CODE(0x004e1f60, nfs::audio::MixMapRecordInbox::ResetPublication);
