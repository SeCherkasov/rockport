#pragma once

namespace nfs::frontend {
struct DialPairStorage { volatile unsigned first[6], second[6]; };
struct DialPairTarget {
    DialPairStorage* volatile storage;
    volatile unsigned& flags;
};
// 524C00: bounded animation-table publication, including the dirty flag.
// The retained first pair also passes through FLD/FST and quiets SNaNs.
void PublishDialPair(DialPairTarget*, const unsigned* pair, unsigned index);

// Required live FE owners. Pair replaces the second half of a bounded table
// row, preserving the first half; Quaternion publishes without composition.
struct DialPublication {
    virtual ~DialPublication() = default;
    virtual bool Matches(void* element, unsigned script) = 0;
    virtual void Select(void* element, unsigned script) = 0;
    virtual void Mark(void* element) = 0;
    virtual void Clear(void* element) = 0;
    virtual void Field(void* element, unsigned value) = 0;
    virtual void Pair(void* element, const unsigned* pair, unsigned index) = 0;
    virtual void Quaternion(void* element, const float* value) = 0;
};
struct RadarRuntime {
    virtual ~RadarRuntime() = default;
    virtual unsigned CameraMode() = 0;
    virtual unsigned char RegistryState() = 0;
    virtual int Ticks() = 0;
    virtual void Chime(unsigned name, unsigned payload) = 0;
};
struct DialScales {
    const volatile float& tenth;
    const volatile float& waitFloor;
    const volatile float& waitScale;
    const volatile float& clockScale;
    const volatile float& degrees;
    const volatile float& radians;
    const volatile float& halfPi;
    const char* soundName;
};
struct NativeRadarDetector {
    void* volatile first;
    void* volatile left;
    void* volatile right;
    void* volatile needle;
    void* volatile needleBacking;
    void* volatile second;
    void* volatile camera;
    volatile float wait;
    volatile float angle;
    volatile int state;
    union { volatile float blink; volatile unsigned blinkWord; };
    volatile unsigned char held, released;
    volatile int stamp;
    DialPublication& publication;
    RadarRuntime& runtime;
    const DialScales& scales;
    void Update(); // 566170
private:
    bool Held() const;
    void Unless(void* const volatile&, unsigned);
    void Place(const unsigned*);
    void Rest();
};
struct ShiftText {
    const char* blue;
    const char* green;
    const char* hot;
    const char* warm;
    const char* grades[4];
};
struct NativeShiftUpdater {
    void* volatile first;
    void* volatile second;
    void* volatile caption;
    void* volatile firstTint;
    void* volatile secondTint;
    volatile int shifts, state, pending, grade;
    volatile unsigned char suppressed;
    volatile float heat;
    DialPublication& publication;
    const ShiftText& text;
    void Update(); // 569780
private:
    void Unless(void* const volatile&, const char*);
};
// 514E20: degrees to the actual sine-table/quaternion path, followed by the
// owning FE object's quaternion publication. Null elements are ignored.
void PublishDialTurn(void* element, float degrees, DialPublication&, const DialScales&);
#if defined(__x86_64__)
using RadarDetector = NativeRadarDetector;
using ShiftUpdater = NativeShiftUpdater;
#endif
} // namespace nfs::frontend
