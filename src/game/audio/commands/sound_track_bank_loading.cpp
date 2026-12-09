#include "game/audio/commands/sound_track_commands.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {

void* SlotOf_8293c0(int index);

namespace {
struct __attribute__((may_alias)) SubBankDescription {
    unsigned char unk_00[6];
    volatile unsigned short reclamationMode;
    unsigned unk_08;
    volatile unsigned sizeLimit;
};
struct __attribute__((may_alias)) SubBankRecord {
    volatile unsigned value;
    volatile unsigned priority;
    volatile unsigned firstSize;
    volatile unsigned secondSize;
};
static_assert(offsetof(SubBankDescription, reclamationMode) == 6);
static_assert(offsetof(SubBankDescription, sizeLimit) == 0xc);
static_assert(sizeof(SubBankRecord) == 16);

using CountBanks = int NFS_THISCALL(void*);
using FindBank = void* NFS_THISCALL(void*, int);
using HasRoom = int NFS_THISCALL(void*);
using Report = void(const char*, ...);

const volatile unsigned char* DriverTable(void* driver) {
    return *reinterpret_cast<const unsigned char* volatile*>(driver);
}
template<class Function>
Function* DriverMethod(const volatile unsigned char* table, unsigned offset) {
    return *reinterpret_cast<Function* const volatile*>(table + offset);
}
template<class Function>
Function* DriverMethod(void* driver, unsigned offset) {
    return DriverMethod<Function>(DriverTable(driver), offset);
}
bool ReportsEnabled() {
    return (*reinterpret_cast<volatile unsigned*>(NFS_AT(data_0090D1E4)) & 0x100u) != 0;
}
const char* ReportText(unsigned address) {
    const char* text = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(text));
    return text;
}

int ValidateRequest(SoundTrackRecord* command, volatile unsigned* words, int& which) {
    void* driver = command->driver;
    if (driver == nullptr) {
        if (ReportsEnabled()) {
            ::nfs::CodeAt<Report>(0x0082f9b0u)(
                ReportText(NFS_AT(rdata_008C61DC)), command->debugName);
        }
        return -14;
    }
    const int count = DriverMethod<CountBanks>(driver, 0x6c)(driver);
    const unsigned whichWord = words[1];
    which = __builtin_bit_cast(int, whichWord);
    if (which >= count) {
        if (ReportsEnabled()) {
            ::nfs::CodeAt<Report>(0x0082f9b0u)(
                ReportText(NFS_AT(rdata_008C61B4)), command->debugName, which);
        }
        return -8;
    }
    driver = command->driver;
    if (DriverMethod<FindBank>(driver, 0x74)(driver, which) != nullptr) {
        if (ReportsEnabled()) {
            ::nfs::CodeAt<Report>(0x0082f9b0u)(
                ReportText(NFS_AT(rdata_008C6180)), command->debugName, which);
        }
        return -188;
    }
    return 0;
}

int MakeRoom(SoundTrackRecord* command, const volatile SubBankDescription* description,
             const volatile SubBankRecord* requested, volatile unsigned* words) {
    // Both totals are held before the descriptor reads and any callbacks.
    const unsigned secondTotal = command->secondLoadedSize;
    const unsigned firstTotal = command->firstLoadedSize;
    const unsigned firstWanted = firstTotal + requested->firstSize;
    const unsigned secondWanted = requested->secondSize + secondTotal;
    auto* const shapeCell = reinterpret_cast<volatile unsigned char*>(words) + 3;
    bool shaped = false;
    if (description != nullptr) shaped = description->reclamationMode != 0;
    *shapeCell = shaped ? 1 : 0;

    // The limit is read even when description is null, as in the native entry.
    const unsigned limit = *reinterpret_cast<const volatile unsigned*>(
        reinterpret_cast<unsigned>(description) + offsetof(SubBankDescription, sizeLimit));
    bool crowded = limit != 0 && (firstWanted > limit || secondWanted > limit);
    if (!crowded) {
        void* const driver = command->driver;
        crowded = DriverMethod<HasRoom>(driver, 0x78)(driver) == 0;
    }
    const unsigned char currentShape = *shapeCell;
    if (currentShape == 0 || !crowded) return 0;

    const unsigned short mode = description->reclamationMode;
    if (mode == 2) {
        void* driver = command->driver;
        const volatile unsigned char* table = DriverTable(driver);
        unsigned lowest = 0x7fffffffu;
        words[0] = 0x7fffffffu;
        int chosen = -1;
        unsigned slot = 0;
        int count = DriverMethod<CountBanks>(table, 0x6c)(driver);
        while (__builtin_bit_cast(int, slot) < count) {
            driver = command->driver;
            auto* const entry = static_cast<SoundTrackBankEntry*>(
                DriverMethod<FindBank>(driver, 0x74)(driver, __builtin_bit_cast(int, slot)));
            if (entry != nullptr) {
                const unsigned priority = entry->priority;
                bool replace = priority < lowest;
                if (priority == lowest) {
                    const unsigned oldestWord = words[0];
                    const int oldest = __builtin_bit_cast(int, oldestWord);
                    replace = entry->lastUse < oldest;
                }
                if (replace) {
                    const int stamp = entry->lastUse;
                    words[0] = __builtin_bit_cast(unsigned, stamp);
                    lowest = priority;
                    chosen = __builtin_bit_cast(int, slot);
                }
            }
            driver = command->driver;
            ++slot;
            count = DriverMethod<CountBanks>(driver, 0x6c)(driver);
        }
        const unsigned requestedWord = words[1];
        const int requestedIndex = __builtin_bit_cast(int, requestedWord);
        if (chosen == requestedIndex) return -13;
        SoundTrackCommands::RetireLoadedTrack(command, chosen);
    } else if (mode == 1) {
        SoundTrackCommands::RetireEarliestLoadedTrack(command);
    }
    return 0;
}

void PublishLoadedBank(SoundTrackRecord* command, const volatile SubBankRecord* record,
                       int which) {
    const unsigned firstSize = record->firstSize;
    const unsigned firstTotal = command->firstLoadedSize;
    const unsigned secondTotal = command->secondLoadedSize;
    command->firstLoadedSize = firstTotal + firstSize;
    const unsigned secondSize = record->secondSize;
    command->secondLoadedSize = secondTotal + secondSize;
    void* const driver = command->driver;
    auto* const entry = static_cast<SubBankRecord*>(
        DriverMethod<FindBank>(driver, 0x74)(driver, which));
    if (entry != nullptr) {
        entry->value = record->value;
        entry->priority = record->priority;
        entry->firstSize = record->firstSize;
        entry->secondSize = record->secondSize;
    }
}
} // namespace

int SoundTrackCommands::LoadSubBankIncoming(volatile unsigned* words) {
    auto* const command = reinterpret_cast<SoundTrackRecord*>(words[0]);
    int which;
    const int validation = ValidateRequest(command, words, which);
    if (validation != 0) return validation;
    const unsigned descriptionIndex = command->key & 0xffu;
    auto* const description = static_cast<SubBankDescription*>(SlotOf_8293c0(descriptionIndex));
    const auto* const record = reinterpret_cast<const volatile SubBankRecord*>(
        reinterpret_cast<unsigned>(description) + 0x14u + static_cast<unsigned>(which) * 16u);
    const int reclamation = MakeRoom(command, description, record, words);
    if (reclamation != 0) return reclamation;

    const unsigned secondSize = record->secondSize;
    const unsigned firstSize = record->firstSize;
    const unsigned loadWord = words[1];
    const int loadIndex = __builtin_bit_cast(int, loadWord);
    const unsigned bytes = (secondSize + firstSize) << 10;
    const int result = QueueTrack(command, loadIndex, __builtin_bit_cast(int, bytes));
    words[0] = __builtin_bit_cast(unsigned, result);
    if (result == 0) PublishLoadedBank(command, record, loadIndex);
    // Entry lookup/publication can alias the original argument/result cell.
    const unsigned replyWord = words[0];
    return __builtin_bit_cast(int, replyWord);
}

// The first native argument is reused as public flag, stamp and result cells.
__attribute__((naked, noipa))
int SoundTrackCommands::LoadSubBank(void*, int) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [body] "i" (&SoundTrackCommands::LoadSubBankIncoming) : "memory");
}

} // namespace nfs::audio

NFS_BIND_CODE(0x008309f0, nfs::audio::SoundTrackCommands::LoadSubBank);
NFS_DIAGNOSTIC_CODE(0x008309f0, nfs::audio::SoundTrackCommands::LoadSubBank);
