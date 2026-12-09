#pragma once
namespace nfs::net {
class PeerLookupSessions final {
public:
    static void* Create(const char* host, int port, const char* user, const char* password);
    static void Destroy(void* record);
    static int Close(void* record, int* first, int* second);
private:
    static void* CreateIncoming(const void* originalArguments);
    static int CloseIncoming(const void* originalArguments);
    friend void* CreatePeerSessionEntry_8642f0();
    friend int ClosePeerSessionEntry_8646a0();
};
}  // namespace nfs::net
