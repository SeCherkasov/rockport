#pragma once

namespace nfs::net {

class PeerLookupController {
public:
    static int Restart(void* lookup, int port, const char* name);
    static int Attach(void* lookup, unsigned socket, const void* name);
    static void Advance(void* lookup);
    // Native 864850/864870: cdecl3/cdecl2, full signed reply and RET0.
    static int SetProperty(void* lookup, unsigned tag, unsigned value);
    static int ReadProperty(void* lookup, unsigned tag);
private:
    static int RestartIncoming(void* original);
    static int AttachIncoming(void* original);
    friend int RestartPeerLookupEntry_864480();
    friend int AttachPeerLookupEntry_864500();
};

}  // namespace nfs::net
