#include "game/net/serial/serial_transport.h"
#include "platform/threads.h"
#include "core/hook.h"
namespace nfs::net { namespace {
template<class T> T& At(void* p,unsigned n) { return *reinterpret_cast<T*>(static_cast<unsigned char*>(p)+n); }
// 0x00858180 and 0x00858270 -- post a body to the connection and, if the
// state was left at five by the call, move it on. The two addresses are the
// same body with a different state, so the state is the template argument.
template <unsigned State>
int PostThenState(void* self, void* body) {
    if (body == nullptr) { return -2; }
    if (At<unsigned>(self, 0xd0) != 1) { return -2; }

    auto const enter = ::nfs::platform::CaptureEnterCriticalSection();
    auto const leave = ::nfs::platform::CaptureLeaveCriticalSection();

    void* const lock = &At<char>(self, 0x1924);
    enter(lock);
    const int answer =
        SerialTransport::Open(self, static_cast<const char*>(body));
    if (At<unsigned>(self, 0xd0) == 5) { At<unsigned>(self, 0xd0) = State; }
    leave(lock);
    return answer;
}

} // namespace
int SerialTransport::Listen(void* self,const char* name) { return PostThenState<3>(self,const_cast<char*>(name)); }
int SerialTransport::Connect(void* self,const char* name) { return PostThenState<2>(self,const_cast<char*>(name)); }
} // namespace nfs::net
NFS_BIND_CODE(0x00858180,nfs::net::SerialTransport::Listen);
NFS_DIAGNOSTIC_CODE(0x00858180,nfs::net::SerialTransport::Listen);
NFS_BIND_CODE(0x00858270,nfs::net::SerialTransport::Connect);
NFS_DIAGNOSTIC_CODE(0x00858270,nfs::net::SerialTransport::Connect);
