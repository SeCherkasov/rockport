#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::sim {

struct SimulationServiceAttachment;
struct ServiceAttachmentEntries;

// These borrowed prefixes describe the service query and detachment callbacks.
struct __attribute__((may_alias)) AttachedSimulationService {
    struct __attribute__((may_alias)) Policy {
        void* unk_00;
        using Close = void NFS_THISCALL(AttachedSimulationService*);
        Close* volatile close;
        using Query = unsigned NFS_THISCALL(AttachedSimulationService*);
        Query* volatile query;
    };
    Policy* volatile policy;
    unsigned char unk_04[8];
    unsigned char volatile closed;

    void CloseOnce();
    __attribute__((force_align_arg_pointer, noipa))
    static unsigned AnswerOrUnavailable(AttachedSimulationService* service);
    __attribute__((force_align_arg_pointer, noipa))
    static unsigned IsReady(AttachedSimulationService* service);
};

struct __attribute__((may_alias)) SimulationServiceAttachment {
    struct __attribute__((may_alias)) Policy {
        unsigned char unk_00[0x14];
        using Accept = unsigned NFS_THISCALL(SimulationServiceAttachment*, unsigned);
        Accept* volatile accept;
        using Detached = void NFS_THISCALL(SimulationServiceAttachment*);
        Detached* volatile detached;
    };
    struct __attribute__((may_alias)) HandleOwner {
        struct __attribute__((may_alias)) Policy {
            unsigned char unk_00[8];
            using Drop = void NFS_THISCALL(HandleOwner*, void*);
            Drop* volatile drop;
        };
        Policy* volatile policy;
    };

    Policy* volatile policy;
    unsigned char unk_04[0x24];
    unsigned volatile serviceCount;
    HandleOwner handleOwner;
    unsigned char unk_30[0x18];
    unsigned char volatile valueBlocked;
    unsigned char unk_49[0x13];
    void* volatile handle;
    unsigned char unk_60[4];
    unsigned volatile unk_64;
    unsigned char volatile unk_68;
    unsigned char unk_69[0x17];
    AttachedSimulationService* volatile current;

    void ReleaseCurrent();
    void ReleaseAll();
    static SimulationServiceAttachment& FromReleaseSubobject(void* subobject);

    // The compatibility reply forwards the callback's full EAX. Rejection
    // clears only AL; this is deliberately not a normalized C++ bool API.
    static unsigned NFS_THISCALL AcceptServiceValue(
        SimulationServiceAttachment*, void* service, unsigned value)
        __attribute__((naked, noinline));

private:
    friend struct ServiceAttachmentEntries;
    bool CanAccept(const void* service) const;
};

static_assert(offsetof(AttachedSimulationService, closed) == 0xc);
static_assert(offsetof(AttachedSimulationService::Policy, close) == 4);
static_assert(offsetof(AttachedSimulationService::Policy, query) == 8);
static_assert(offsetof(SimulationServiceAttachment::Policy, accept) == 0x14);
static_assert(offsetof(SimulationServiceAttachment::Policy, detached) == 0x18);
static_assert(offsetof(SimulationServiceAttachment::HandleOwner::Policy, drop) == 8);
static_assert(offsetof(SimulationServiceAttachment, serviceCount) == 0x28);
static_assert(offsetof(SimulationServiceAttachment, handleOwner) == 0x2c);
static_assert(offsetof(SimulationServiceAttachment, valueBlocked) == 0x48);
static_assert(offsetof(SimulationServiceAttachment, handle) == 0x5c);
static_assert(offsetof(SimulationServiceAttachment, unk_64) == 0x64);
static_assert(offsetof(SimulationServiceAttachment, unk_68) == 0x68);
static_assert(offsetof(SimulationServiceAttachment, current) == 0x80);

}  // namespace nfs::sim
