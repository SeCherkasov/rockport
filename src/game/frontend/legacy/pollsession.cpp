#include "core/field.h"
#include "game/net/sessions/session_record_lookup.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL SettleOptionRowWidgets_54bd20(void* self);
void ReportCode_513b50(void* screen, int code);
}  // namespace nfs::frontend



// PollOrDelegate, PollSession, zFe.obj.

namespace nfs::frontend {
void* SingletonAt9b4c08();
}  // namespace nfs::frontend

namespace nfs::net {template <unsigned short Value>
int SetWord_837840(void* self, void* key);
}  // namespace nfs::net


namespace nfs::sweep48 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

inline void CopyWords(void* destination, const void* source, unsigned words) {
    __asm__ __volatile__("rep movsl"
                         : "+D"(destination), "+S"(source), "+c"(words)
                         :
                         : "memory");
}
using SelfFn = void NFS_THISCALL(void* self);                             // ret

}  // namespace

// ---------------------------------------------------------------------
// 0x0054BF70 -- poll the session record. 0x00513BC0 answers with a 0x27C-byte
// record that the original copies into its own frame with `rep movsd` before
// reading it, so the copy is spelt out here too: at -O3 a loop would become a
// call to memcpy, and the original makes no call there.
// ---------------------------------------------------------------------
void NFS_THISCALL PollSession_54bf70(void* self) {
    using FetchFn = void*(void* scratch, unsigned level);        // ret
    using ReportFn = void(void* owner, int handle);              // ret

    if (At<unsigned>(self, 0x104) == 0) {
        return;
    }

    void* key = Bytes(At<void*>(self, 0x68), 0x18);
    const unsigned level =
        reinterpret_cast<unsigned>(::nfs::net::SessionRecordLookup::FindByKey(
            ::nfs::frontend::SingletonAt9b4c08(), key));

    unsigned char scratch[0x280];
    void* source = ::nfs::CodeAt<FetchFn>(0x00513bc0u)(scratch, level);

    unsigned record[0x9f];
    CopyWords(record, source, 0x9f);

    if (At<unsigned>(record, 0x58) == 0 || At<unsigned>(record, 0x18) == 0 ||
        At<unsigned>(record, 0x28) == 0) {
        return;
    }

    const int handle = ::nfs::net::SetWord_837840<0u>(
        At<void*>(::nfs::frontend::SingletonAt9b4c08(), 0xf8),
        Bytes(record, 0x5c));
    if (handle != 0) {
        ::nfs::Named<ReportFn>(&::nfs::frontend::ReportCode_513b50)(At<void*>(self, 0x10), handle);
    }
    // 0x0054BD20 is ours (frontend::SettleOptionRowWidgets_54bd20), same
    // thiscall shape; the original calls it by address, so CodeAt.
    ::nfs::Named<SelfFn>(&::nfs::frontend::SettleOptionRowWidgets_54bd20)(self);
}

// ---------------------------------------------------------------------
// 0x00557300 -- the same poll as 0x0054BF70 with one field more.
// Word +0x30 of the record aborts, and word +0x28 -- which 0x0054BF70 demands
// be set -- sends the work there instead. Only when both are clear does this
// one take 0x0054BF70's own tail, and it asks 0x00837840 (the `1` form) where
// 0x0054BF70 asks 0x00837890 (the `0` form).
// The record is copied out of 0x00513BC0's answer with `rep movsd` for the
// same reason as at 0x0054BF70: a loop would become memcpy at -O3.
// ---------------------------------------------------------------------
void NFS_THISCALL PollOrDelegate_557300(void* self) {
    using FetchFn = void*(void* scratch, unsigned level);
    using ReportFn = void(void* owner, int handle);

    if (At<unsigned>(self, 0x104) == 0) {
        return;
    }

    void* key = Bytes(At<void*>(self, 0x68), 0x18);
    const unsigned level =
        reinterpret_cast<unsigned>(::nfs::net::SessionRecordLookup::FindByKey(
            ::nfs::frontend::SingletonAt9b4c08(), key));

    unsigned char scratch[0x280];
    void* source = ::nfs::CodeAt<FetchFn>(0x00513bc0u)(scratch, level);

    unsigned record[0x9f];
    CopyWords(record, source, 0x9f);

    if (At<unsigned>(record, 0x58) == 0 || At<unsigned>(record, 0x18) == 0 ||
        At<unsigned>(record, 0x30) != 0) {
        return;
    }
    if (At<unsigned>(record, 0x28) != 0) {
        PollSession_54bf70(self);
        return;
    }

    const int handle = ::nfs::net::SetWord_837840<1u>(
        At<void*>(::nfs::frontend::SingletonAt9b4c08(), 0xf8),
        Bytes(record, 0x5c));
    if (handle != 0) {
        ::nfs::Named<ReportFn>(&::nfs::frontend::ReportCode_513b50)(At<void*>(self, 0x10), handle);
    }
    // 0x0054BD20 is ours (frontend::SettleOptionRowWidgets_54bd20), and the
    // declaration above matches it: thiscall, `this` in ecx, bare `ret`. The
    // original calls it by address here, so the call has to reach whatever
    // lives at that address -- hence CodeAt, not OriginalAt.
    ::nfs::Named<SelfFn>(&::nfs::frontend::SettleOptionRowWidgets_54bd20)(self);
}

}  // namespace nfs::sweep48

NFS_BIND_CODE(0x0054bf70, nfs::sweep48::PollSession_54bf70);
NFS_DIAGNOSTIC_CODE(0x0054bf70, nfs::sweep48::PollSession_54bf70);
NFS_BIND_CODE(0x00557300, nfs::sweep48::PollOrDelegate_557300);
NFS_DIAGNOSTIC_CODE(0x00557300, nfs::sweep48::PollOrDelegate_557300);
