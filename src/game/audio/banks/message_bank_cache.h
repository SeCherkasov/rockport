#pragma once

namespace nfs::audio {

// Eight cached bank payloads and the route word published beside each one.
class MessageBankCache final {
public:
    static int IsBelow(void* probe, void* subject);
    static int Find(const void* probe, void** destination);
    static int Admit(void* payload, unsigned route);
    static void Reset();
    // Invalidate matching cached rows; retain the native final full EAX word.
    static unsigned InvalidateRoute(unsigned route);

    // Original admission entry: payload in ESI, route in EDI, no stack words.
    static int NativeAdmit();

private:
    typedef unsigned Word __attribute__((may_alias));
    struct AdmissionFrame;
    static int IsBelowIncoming(volatile Word* input);
    static int FindIncoming(volatile Word* input);
    static unsigned InvalidateRouteIncoming(volatile Word* input);
    static int AdmitWithFrame(void* payload, unsigned route, AdmissionFrame* frame);
};

} // namespace nfs::audio
