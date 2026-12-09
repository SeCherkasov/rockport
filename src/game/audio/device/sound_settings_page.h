#pragma once

namespace nfs::audio {
// The existing middleware parameter page. Operations borrow caller buffers;
// they do not allocate a page or take ownership of its storage.
class SoundSettingsPage final {
public:
    static constexpr unsigned ByteCount = 0xcc;

    static int Snapshot(void* destination);
    static int Adopt(void* source);

    // Convert rate/fraction inputs and publish their original page fields.
    static int UpdateRate30(float rate)
        __attribute__((force_align_arg_pointer));
    static int UpdateFraction43(int reserved, float fraction)
        __attribute__((force_align_arg_pointer));

    // Integer page access keeps the complete snapshot alive through each call.
    static int UpdateWord24(unsigned short value)
        __attribute__((force_align_arg_pointer));
    static int ReadByte2a(int reserved, int* result)
        __attribute__((force_align_arg_pointer));
    static int ClampToRange(int reserved, int value, int* result)
        __attribute__((force_align_arg_pointer));
    // Clear the caller byte before querying; provider errors are mapped.
    static int ReadLayoutActive(int index, unsigned char* active)
        __attribute__((force_align_arg_pointer));

    // Snapshot first, then adopt the page or queue the indicated field.
    // The first word is reserved; field names retain their page offsets.
    static int UpdateWord26(int reserved, int value)
        __attribute__((force_align_arg_pointer));
    static int UpdateByte2a(int reserved, unsigned char value)
        __attribute__((force_align_arg_pointer));
    // Consume output-mode and page-field requests in their original order.
    static int ApplyPending(void* page);
    // The original first word is unused. Both entries prepare the existing
    // device identity; PrepareLayout also clears the caller's nine bytes.
    static int PrepareLayout(unsigned char* reserved, unsigned char* layout);
    static int PrepareDefault();

    static unsigned ReadIdentityState();
    // Bootstrap the existing identity/defaults, or copy its cached nine bytes.
    static int PrepareIdentity(unsigned char* out)
        __attribute__((force_align_arg_pointer));
    // The first incoming word is reserved; outputs may alias existing storage.
    static void ReadIndexRange(int reserved, unsigned* first, unsigned* limit);

private:
    static int SnapshotIncoming(const volatile unsigned* words);
};
} // namespace nfs::audio
