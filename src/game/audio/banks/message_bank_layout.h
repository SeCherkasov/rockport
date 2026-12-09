#pragma once
#include "core/original.h"

namespace nfs::audio {
// Variable bank sections, row tables, and tagged row flags.
class MessageBankLayout final {
public:
    struct __attribute__((may_alias)) OptionalSection {
        unsigned count;
        unsigned char* data;
    };
    static void* RelativeEntry(void* block, int index);
    static void* RecordTail(const void* record);
    static void* RecordSlot(void* block, unsigned index);
    static unsigned ShapeNibble(void* record);
    // AL is the flag; the native entry also retains the pointer's high 24 bits.
    static unsigned char SectionFlagBit(void* record);
    static void* MappedSlot(void* block, const unsigned char* map, unsigned index);
    // Publish the first DWORD before reading the second byte/output word.
    static unsigned SplitShapeBytes(void* record, unsigned* first, unsigned* second);
    // Writes high BYTE, middle BYTE, then low WORD into the actual first argument.
    static unsigned ComposeRecordClass(unsigned high, unsigned middle, unsigned low);
    static unsigned char* PackedData(void* record)
        __attribute__((noipa, force_align_arg_pointer));
    // Borrowed index cell becomes the shift counter for each output byte.
    static void ReadPackedPair(void* record, unsigned* first, unsigned* second,
                               volatile unsigned* indexAndShift)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned char* BitmapEnd(void* record);
    // Zero leaves the output untouched; one publishes count then data.
    static int ReadOptionalSection(void* record, OptionalSection* output);
    static unsigned char* HeaderEnd(void* record);
    static unsigned char* RowBase(void* record);
    static unsigned char* Rows(void* record);
    static unsigned char* RowEnd(void* record);
    static unsigned ReadWord(void* record, unsigned index);
    static unsigned ReadMask(void* record);
    // Direct slot or a linked slot; linked hits still visit later entries.
    static int MentionsSlot(const void* entries, unsigned slot)
        __attribute__((noipa, force_align_arg_pointer));
    static void ApplyTaggedFlags(void* header, void* record,
                                 const unsigned char* order);
    static void ClearFlag(void* record, int bit);
    // Original register entries: header/bit in EAX, remaining words on stack.
    static void NFS_REGPARM3 ApplyTaggedFlagsEntry(void*, int, int, void*,
                                                  const unsigned char*);
    static void NFS_REGPARM3 ClearFlagEntry(int, int, int, void*);
private:
    typedef unsigned Word __attribute__((may_alias));
    static int ReadOptionalSectionIncoming(volatile Word* input);
    static unsigned ComposeRecordClassIncoming(volatile Word* input);
    static unsigned ReadWordIncoming(volatile Word* input);
    static void* MappedSlotIncoming(volatile Word* input);
    static unsigned SplitShapeBytesIncoming(volatile Word* input);
    static void ApplyTaggedFlagsIncoming(void* header, volatile Word* input);
};
} // namespace nfs::audio
