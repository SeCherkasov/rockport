#include "game/message/events/arena_storage.h"
#include "game/lua/state/value_stack.h"
#include "game/message/events/event_scratch.h"
#include "core/original_data/location.h"
#include "game/message/original_data/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

using nfs::message::EventScratch;

// Fourteen copies of one static initialiser. Each is handed a range of
// eight-byte records; if the range is empty it takes sixteen bytes off the
// bump pointer at 0x00920390 and writes its own descriptor and that length
// into them. The answer is always zero.
//
// The bump pointer moves whether or not the block is used: the original reads
// it, advances it, stores it back and only then looks at what it read.

namespace nfs::message {
namespace {

unsigned char** const kBump = reinterpret_cast<unsigned char**>(::nfs::message::EventArenaCursorAddress());

}  // namespace

template <auto Descriptor>
unsigned NoteEmptyRange(const void* range) {
    if (::nfs::lua::ValueStack::Count(
            static_cast<const ::nfs::lua::ValueStack*>(range)) != 0) {
        return 0;
    }
    unsigned char* const slot = *kBump;
    *kBump = slot + 0x10;
    if (slot == nullptr) {
        return 0;
    }
    *reinterpret_cast<unsigned*>(slot + 4) = 0x10;
    *reinterpret_cast<unsigned*>(slot) = Descriptor.Address();
    return 0;
}


// Ten more of the same initialiser, differing only in that they copy a word
// from a global into the third slot of the block. The original reads that
// global after the bump pointer has already moved, so the order here is the
// order there.
template <auto Descriptor, auto Source>
unsigned NoteEmptyRangeFrom(const void* range) {
    if (::nfs::lua::ValueStack::Count(
            static_cast<const ::nfs::lua::ValueStack*>(range)) != 0) {
        return 0;
    }
    unsigned char* const slot = *kBump;
    *kBump = slot + 0x10;
    if (slot == nullptr) {
        return 0;
    }
    *reinterpret_cast<unsigned*>(slot + 4) = 0x10;
    *reinterpret_cast<unsigned*>(slot) = Descriptor.Address();
    *reinterpret_cast<unsigned*>(slot + 8) =
        *reinterpret_cast<const unsigned*>(Source.Address());
    return 0;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x0062a4c0, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A66F8, 0x8)>);
NFS_DIAGNOSTIC_CODE(0x0062a4c0, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A66F8, 0x8)>);
NFS_BIND_CODE(0x0062aa50, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A6810, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x0062aa50, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A6810, 0x10)>);
NFS_BIND_CODE(0x0062adc0, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A684C, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x0062adc0, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A684C, 0x10)>);
NFS_BIND_CODE(0x0062ae30, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A6864, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x0062ae30, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A6864, 0x10)>);
NFS_BIND_CODE(0x0062b0d0, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A68D4, 0x14)>);
NFS_DIAGNOSTIC_CODE(0x0062b0d0, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A68D4, 0x14)>);
NFS_BIND_CODE(0x0062b140, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A68F0, 0x14)>);
NFS_DIAGNOSTIC_CODE(0x0062b140, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A68F0, 0x14)>);
NFS_BIND_CODE(0x0062b6e0, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A69C8, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x0062b6e0, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A69C8, 0x10)>);
NFS_BIND_CODE(0x0062bd30, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A6A64, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x0062bd30, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A6A64, 0x10)>);
NFS_BIND_CODE(0x0062d2e0, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A6D78, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x0062d2e0, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A6D78, 0x10)>);
NFS_BIND_CODE(0x00630340, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A72D0, 0xc)>);
NFS_DIAGNOSTIC_CODE(0x00630340, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A72D0, 0xc)>);
NFS_BIND_CODE(0x00630540, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A7334, 0x18)>);
NFS_DIAGNOSTIC_CODE(0x00630540, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A7334, 0x18)>);
NFS_BIND_CODE(0x006305e0, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A7354, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x006305e0, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A7354, 0x10)>);
NFS_BIND_CODE(0x006311c0, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A74E8, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x006311c0, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A74E8, 0x10)>);
NFS_BIND_CODE(0x00631ee0, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A7620, 0x8)>);
NFS_DIAGNOSTIC_CODE(0x00631ee0, nfs::message::NoteEmptyRange<NFS_COPY_LOCATION(rdata_008A7620, 0x8)>);

NFS_BIND_CODE(0x0062aea0,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A687C, 0x14), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_DIAGNOSTIC_CODE(0x0062aea0,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A687C, 0x14), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_BIND_CODE(0x0062bb70,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A6A14, 0x10), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_DIAGNOSTIC_CODE(0x0062bb70,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A6A14, 0x10), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_BIND_CODE(0x0062bbe0,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A6A2C, 0x10), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_DIAGNOSTIC_CODE(0x0062bbe0,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A6A2C, 0x10), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_BIND_CODE(0x0062cf50,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A6CF0, 0x14), ::nfs::message::EventScratchLocation<EventScratch::Slot::AuxiliaryKey>{}>);
NFS_DIAGNOSTIC_CODE(0x0062cf50,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A6CF0, 0x14), ::nfs::message::EventScratchLocation<EventScratch::Slot::AuxiliaryKey>{}>);
NFS_BIND_CODE(0x0062d350,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A6D90, 0x14), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_DIAGNOSTIC_CODE(0x0062d350,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A6D90, 0x14), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_BIND_CODE(0x0062d770,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A6E00, 0x14), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_DIAGNOSTIC_CODE(0x0062d770,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A6E00, 0x14), ::nfs::message::EventScratchLocation<EventScratch::Slot::SourceKey>{}>);
NFS_BIND_CODE(0x00630650,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A736C, 0xc), ::nfs::message::EventScratchLocation<EventScratch::Slot::SequencerOwnerWord>{}>);
NFS_DIAGNOSTIC_CODE(0x00630650,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A736C, 0xc), ::nfs::message::EventScratchLocation<EventScratch::Slot::SequencerOwnerWord>{}>);
NFS_BIND_CODE(0x00630d20,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A7438, 0x14), ::nfs::message::EventScratchLocation<EventScratch::Slot::TriggerPayload>{}>);
NFS_DIAGNOSTIC_CODE(0x00630d20,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A7438, 0x14), ::nfs::message::EventScratchLocation<EventScratch::Slot::TriggerPayload>{}>);
NFS_BIND_CODE(0x00631dc0,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A75F0, 0x14), ::nfs::message::EventScratchLocation<EventScratch::Slot::AuxiliaryKey>{}>);
NFS_DIAGNOSTIC_CODE(0x00631dc0,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A75F0, 0x14), ::nfs::message::EventScratchLocation<EventScratch::Slot::AuxiliaryKey>{}>);
NFS_BIND_CODE(0x006322a0,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A76F4, 0x10), ::nfs::message::EventScratchLocation<EventScratch::Slot::AuxiliaryKey>{}>);
NFS_DIAGNOSTIC_CODE(0x006322a0,
            nfs::message::NoteEmptyRangeFrom<NFS_COPY_LOCATION(rdata_008A76F4, 0x10), ::nfs::message::EventScratchLocation<EventScratch::Slot::AuxiliaryKey>{}>);
