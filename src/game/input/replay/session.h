#pragma once

namespace nfs::replay {

struct JoylogBuffer;

class ReplaySession {
public:
    ReplaySession(unsigned& requested, unsigned& playback, unsigned& capture,
                  JoylogBuffer*& input, JoylogBuffer*& output)
        : requested_(requested), playback_(playback), capture_(capture),
          input_(input), output_(output) {}

    bool IsPlaying() const { return playback_ != 0; }
    bool IsRecording() const { return capture_ != 0; }
    void Initialize();
    unsigned Read(unsigned bits, unsigned channel);
    int ReadSigned(unsigned bits, unsigned channel);
    void ReadBytes(unsigned char* bytes, int count, unsigned channel);
    int Record(unsigned value, int bits, unsigned channel);
    void RecordFrame(unsigned ticks, unsigned frame);
    void RecordBytes(const signed char* bytes, int count, unsigned channel);
    unsigned Exchange(unsigned value, unsigned bits, unsigned channel);
    float ExchangeFloatBits(unsigned valueBits, unsigned channel);
    unsigned RecordOrCheck(unsigned value, unsigned bits, unsigned channel);
    void StopPlayback();
    void Flush();
    void VerifyCounters(unsigned total, unsigned counted, unsigned randomState, unsigned saved);
    void ScanNearby() const;
    unsigned RecordingPosition() const;
    void* LoadInputFile(int* length) const;
    void SyncText(char* text, unsigned channel);
    void SyncText(unsigned short* text, unsigned channel);
    int SyncTextBounded(char* text, unsigned channel, unsigned capacity);
    void SeedRandom();

private:
    // References keep legacy callbacks and the typed session on the same state.
    unsigned& requested_;
    unsigned& playback_;
    unsigned& capture_;
    JoylogBuffer*& input_;
    JoylogBuffer*& output_;
};

ReplaySession& CurrentSession();
unsigned CaptureStateWord();
unsigned PlaybackStateWord();
void InitializeReplay();
void WriteReplayHeader();
void ServiceReplayFlush();
void VerifyFrameState();
// Diagnostic copied deliveries only; ordinary sessions leave these dormant.
extern bool benchEnabled;
inline bool BenchEnabled() { return benchEnabled; }
// Versioned manual benchmark streams only; legacy sessions retain host input.
extern bool benchFrontendV2;
inline bool BenchFrontendV2Enabled() { return benchFrontendV2; }
// New manual BJV3 only; never changes native or earlier stream identities.
extern bool benchQueueIdentityV3;
[[noreturn]] void BenchFailure(const char* reason);
void BenchFrameBoundary();
// Isolated bench playback only; no fields are added to native Joylog objects.
bool CopyValidatedBenchWindow(JoylogBuffer& buffer, int from, int length);
void ReleaseValidatedBenchInput(const JoylogBuffer* buffer);

}  // namespace nfs::replay
