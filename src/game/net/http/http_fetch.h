#pragma once

#include "core/original.h"

namespace nfs::net {

class HttpFetch {
public:
    // A turn may cross several states; only a complete body returns a pointer.
    static char* NFS_THISCALL Pump(void* fetch);
    static void Close(void* fetch);
    static int Send(void* fetch, const void* bytes, int length);
    static int Receive(void* fetch, void* bytes, int room);
    static int PostForm(void* fetch, const char* host, int port,
        const char* path, const char* session, const char* body);

    static int Get(void* fetch, const char* host, int port,
        const char* path, const char* session);

private:
    static int PostFormIncoming(void* original, const char* host, const char* body);
    friend int PostFormEntry_863aa0();
    static int GetIncoming(void* original, const char* host, const char* path);
    friend int GetFetchEntry_863a40();
    static int OpenRequest(const char* host, int port, const char* request, void* fetch);
};

}  // namespace nfs::net
