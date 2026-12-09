#pragma once
#include "core/original.h"
namespace nfs::net {
struct ReportingSessionState;
struct ReportingPeerLink;
class ReportingSessions final {
public:
    // 0x0085CA00: session in EAX, full signed reply, native4 entry, RET0.
    static int NFS_REGPARM3 __attribute__((force_align_arg_pointer))
        AdvanceLinks(void* session);
    // 0x0085CD80: cdecl1 void, native4 entry, RET0.
    static void __attribute__((force_align_arg_pointer)) ClearPeers(void* session);
    // Whole retirement/compaction operation; native 85C950 retains its EBX bridge.
    static int __attribute__((force_align_arg_pointer)) SweepMarkedPeers(void* session);
    // 0x0085CD00: cdecl3 full signed result, native4 entry, RET0.
    static int __attribute__((force_align_arg_pointer))
        DropPeer(unsigned char* session, const char* name, int index);
    // 0x0085D140: native4 cdecl5, full allocation pointer reply, RET0.
    static void* __attribute__((force_align_arg_pointer)) Create(
        const char* name, void* owner, int count, void* callback, void* context);
    static int Start(void* session, const char* name, const void* setup);
    static char* StartWithTitle(ReportingSessionState*, const char* title,
                                const char* name, const void* setup)
        __attribute__((naked, noipa));
    static void Destroy(void* session);
    // Native cdecl1 fronts preserve incoming EAX when automatic turns are off.
    static int Turn(void* session) __attribute__((naked, noipa));
    static int TurnWhenLive(void* session) __attribute__((naked, noipa));
    static void OpenPeer(void* session, void* status, void* link, int index, int kind);
    static int BuildPeerChannelName(const ReportingSessionState&, const ReportingPeerLink&,
                                    char* destination, unsigned capacity,
                                    int index, const char* kind);
    static int BuildPeerChannelNameEntry(int index, const char* kind)
        __attribute__((naked, noipa));
    static unsigned NFS_FASTCALL SelectPeerAddressEntry(
        const ReportingSessionState*, const ReportingPeerLink*);
    static unsigned BuildPairChannelName(ReportingSessionState*, ReportingPeerLink*,
                                         char* destination, unsigned capacity);
    // Native 85BFA0: session EAX plus peer/destination/capacity, full EAX/RET0.
    static unsigned BuildPairChannelNameEntry(ReportingPeerLink*, char*, unsigned)
        __attribute__((naked, noipa));
    static int AdvanceVoice(ReportingSessionState*, ReportingPeerLink*, int carried)
        __attribute__((naked, noipa));
    // Native 85C510: session EAX, peer EBX, late carried actualS4, RET0.
    static int AdvanceVoiceEntry(int carried) __attribute__((naked, noipa));
    static int AdvanceGameRelay(ReportingSessionState*, ReportingPeerLink*, int carried)
        __attribute__((naked, noipa));
    // Native 85C260: session ECX, held peer actualS4, late carried actualS8, RET0.
    static int AdvanceGameRelayEntry(ReportingPeerLink*, int carried)
        __attribute__((naked, noipa));
private:
    static int AdvanceGameRelayIncoming(ReportingSessionState*, ReportingPeerLink*,
                                         const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned BuildPairNameIncoming(ReportingSessionState*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static int AdvanceVoiceIncoming(ReportingSessionState*, ReportingPeerLink*,
                                     const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static int RunTurn(void* session, unsigned incomingReply, unsigned automaticOnly)
        __attribute__((noipa, force_align_arg_pointer));
    static int StartIncoming(const void* originalArguments);
    static char* StartWithTitleIncoming(const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static int BuildPeerChannelNameIncoming(
        const volatile unsigned*, unsigned capacity, char* destination,
        const ReportingSessionState*, const ReportingPeerLink*)
        __attribute__((noipa, force_align_arg_pointer));
    static void OpenIncoming(void* session, void* status, void* link, void* originalArguments);
    friend int StartReportingSessionEntry_85d210();
    friend void OpenReportingPeerEntry_85c770();
};
}  // namespace nfs::net
