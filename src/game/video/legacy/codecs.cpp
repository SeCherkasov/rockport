#include "game/video/decoder/colour_tables.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/egami/image_descriptor.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "core/original_data/location.h"
#include "game/egami/shape_elements.h"
#include "game/video/decoder/mad_bitstream.h"
#include "game/video/decoder/mad_decoder_tables.h"
#include "game/video/decoder/mad_workspace.h"
#include "game/video/vp6/vp6_frame_decoder.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/legacy/class_008c2850.h"
#include "core/original_data/shared/objects.h"
#include "game/video/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::egami {
void Release_7e94f0(void* node);
}  // namespace nfs::egami
namespace nfs::video {
void BuildDecoderTables_7fab21();
void* NFS_THISCALL Construct_7fa62e(void* self);
}  // namespace nfs::video



// The video codecs the game plays its movies with, from 0x007F9173 to
// 0x007FB0F9.
//
// Three layers sit next to each other in this run. At the bottom is the colour
// conversion of the software YUV player: a table of one qword per luma value
// and two more per chroma value, built once from the four broadcast
// coefficients, and the writer that packs three planes into one interleaved
// word. Above it are two codec objects -- one whose error text names VP6, one
// whose error text names MAD -- that are the same class written twice: a free
// list and a used list of frames, a constructor that asks the shape allocator
// for a surface, and a destructor that drains both lists. At the top is the
// bitstream reader of the MAD decoder: the shift register that refills itself
// from the halfword cursor, the Huffman step that reads it, and the block
// expanders that spread one dequantised coefficient plane over a strided
// destination.
//
// What binds them into one file is that they are neighbours in the image and
// that each of them fits in one reading. Nothing here touches game state; all
// of it runs only while a movie plays.
//
// Ten addresses of the run are not taken; the reasons stand at the end of the
// namespace.


namespace nfs::shape22 {
unsigned Report_7f823d(void* argument);
}  // namespace nfs::shape22

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// A float the game keeps in its own image, read where the original reads it.
float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The two-pointer link the frame lists are built out of: next first, then
// previous, and a head that points at itself when the list is empty. A frame
// carries its link eight bytes into itself, which is why every walk here ends
// in a subtraction of eight.
struct Link {
    Link* next;
    Link* prev;
};

Link* LinkAt(void* base, unsigned offset) {
    return reinterpret_cast<Link*>(static_cast<unsigned char*>(base) + offset);
}

// Off the front of a list, with both of the node's own pointers poisoned. The
// original writes 0xb into them, which is not a pointer and not zero: a node
// that is walked after this faults on the first step rather than looking empty.
Link* PopFront(Link* head) {
    Link* const node = head->next;
    node->prev->next = node->next;
    node->next->prev = node->prev;
    node->next = reinterpret_cast<Link*>(0xb);
    node->prev = reinterpret_cast<Link*>(0xb);
    return node;
}

// On to the back of one.
void PushBack(Link* head, Link* node) {
    Link* const tail = head->prev;
    tail->next = node;
    head->prev = node;
    node->prev = tail;
    node->next = head;
}

// Both lists of a codec are emptied the same way, and the two codecs differ
// only in whom they hand each frame to. The original writes the poison into the
// node before the release call, not after: the release runs the frame's own
// destructor, and that must not find a live link.
template <unsigned Release>
void DrainList(Link* head) {
    while (head->next != head) {
        Link* const node = PopFront(head);
        void* const frame = reinterpret_cast<unsigned char*>(node) - 8;
        if (frame != nullptr) {
            CodeAt<void* NFS_THISCALL(void*, unsigned)>(Release)(frame, 1u);
        }
    }
}

// Sixty-four bits of signed product, kept as sixteen fractional bits and
// rounded on the bit that falls off the bottom. The original spells it
// `imul; shl edx,0x10; shr eax,0x10; adc eax,edx` -- the carry the shift leaves
// behind is bit fifteen of the low half, and the add of it is the rounding.
int FixedMul(int left, int right) {
    const long long product = static_cast<long long>(left) * right;
    return static_cast<int>(static_cast<unsigned>(product >> 16) +
                            static_cast<unsigned>((product >> 15) & 1));
}


}  // namespace


// To the nearest whole number, away from zero, and zero for zero. The original
// asks the comparison twice, once for each side, and answers 0 without going
// near the conversion when neither side holds -- which is also what it does for
// a value that compares against nothing at all.
int Round_7f992c(float value) {
    const float zero = Constant(NFS_AT(sharedFloatZero));
    const float half = Constant(NFS_AT(sharedGeneralHalf));
    if (value > zero) {
        return static_cast<int>(static_cast<long double>(value) + half);
    }
    if (value < zero) {
        return static_cast<int>(static_cast<long double>(value) - half);
    }
    return 0;
}

// The three colour tables, one qword per index in each.
//
// The luma table carries the sample in all three colour lanes and 0xff in the
// fourth; the two chroma tables carry the four broadcast coefficients spread so
// that adding one entry of each to one entry of the luma table gives the pixel.
// 1.772 and -0.3441 belong to the blue-difference sample, -0.7141 and 1.402 to
// the red-difference one, and the lane each lands in is where the sum wants it:
// blue and green for the first, green and red for the second.
//
// The flag the swap keeps its state in is cleared at the end, so that whoever
// asks for byte-swapped tables next does the swap again.
void FillTables_7f996a() {
    BuildColourTables(::nfs::OpaqueAt<VideoColourEntry>(NFS_AT(data_00908648)),
                      ::nfs::OpaqueAt<VideoColourEntry>(NFS_AT(data_00908E48)),
                      ::nfs::OpaqueAt<VideoColourEntry>(NFS_AT(data_00909648)),
                      *reinterpret_cast<unsigned*>(NFS_AT(bss_009BFE18)));
}

// Two questions a movie object forwards to whatever it is playing, and the
// answer it gives when it is playing nothing. Both end in a jump rather than a
// call, so the slot behind them takes nothing beyond its own `this` and answers
// where these two answer: the first in eax, the second on the stack of the
// coprocessor.
int NFS_THISCALL AskCount_7f9aad(void* self) {
    void* const player = At<void*>(self, 0x18);
    if (player == nullptr) {
        return 0;
    }
    using Slot = int NFS_THISCALL(void*);
    Slot* const* const table = *reinterpret_cast<Slot* const* const*>(player);
    return table[3](player);
}

float NFS_THISCALL AskRate_7f9abe(void* self) {
    void* const player = At<void*>(self, 0x18);
    if (player == nullptr) {
        return Constant(NFS_AT(sharedFloatZero));
    }
    using Slot = float NFS_THISCALL(void*);
    Slot* const* const table = *reinterpret_cast<Slot* const* const*>(player);
    return table[4](player);
}

// Four words in, the last of them first. The order is the original's and
// nothing depends on it -- the four fields do not overlap.
void* NFS_THISCALL StoreFour_7f9b6e(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned fourth) {
    At<unsigned>(self, 0xc) = fourth;
    At<unsigned>(self, 0x0) = first;
    At<unsigned>(self, 0x4) = second;
    At<unsigned>(self, 0x8) = third;
    return self;
}

// Width and height on to the surface the movie draws into. The surface is
// looked up through the bound of the object we are called on, and only sixteen
// bits of the argument reach the field.
template <unsigned Offset>
void* NFS_THISCALL SetBoundField(void* self, unsigned value) {
    void* const bound = ::nfs::egami::FindShapeElement(self, ::nfs::egami::ShapeElementKind::Image);
    At<unsigned>(bound, Offset) = static_cast<unsigned short>(value);
    return bound;
}

// The four-character tag of a chunk, read big-endian out of the header the
// chunk points at. With no chunk the answer is the tag of the format itself,
// which is what the callers then compare against.
template <unsigned Absent>
unsigned NFS_REGPARM3 ReadTag(void* chunk) {
    if (chunk == nullptr) {
        return Absent;
    }
    return ::nfs::CodeAt<unsigned(void*, unsigned)>(0x007f774fu)(
        At<void*>(chunk, 0x4), 4u);
}

// A frame: three counters, then a surface of the size asked for, made through
// the shape creator with a request the original fills out on its own stack.
// The request is 0xc0 bytes and is left uninitialised until its constructor
// runs, which is what the original does with it too.
template <unsigned Kind, bool Extra>
void* NFS_THISCALL CreateFrame(void* self, unsigned width, unsigned height) {
    At<unsigned>(self, 0x8) = 3;
    At<unsigned>(self, 0xc) = 3;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x0) = Kind;

    egami::ImageDescriptor request;
    request.Reset();
    At<unsigned>(&request, 0x18) = width;
    At<unsigned>(&request, 0x1c) = height;
    At<unsigned>(&request, 0x04) = 2;
    At<unsigned>(&request, 0x14) = 0x6c;
    if (Extra) {
        At<unsigned>(&request, 0x50) = 1;
    }
    At<void*>(self, 0x4) = ::nfs::CodeAt<void*(void*, void*)>(0x007eada0u)(
        &request, reinterpret_cast<void*>(::nfs::video::MovieMemoryHookState().context));
    return self;
}

// The frame gives its surface back and both of its counters go to the value the
// class uses for "gone". 0x007F9E28 and 0x007FA4F4 are the same bytes twice,
// one per codec, and one body stands for both.
void NFS_THISCALL ReleaseSurface_7f9e28(void* self) {
    void* const surface = At<void*>(self, 0x4);
    if (surface != nullptr) {
        ::nfs::Named<void(void*)>(&::nfs::egami::Release_7e94f0)(surface);
        At<void*>(self, 0x4) = nullptr;
    }
    At<unsigned>(self, 0x8) = 7;
    At<unsigned>(self, 0xc) = 7;
}

// One frame off the free list and on to the used list, marked with what it is
// going to hold. With the free list empty the codec says so and answers
// nothing; the text is the one in the image, because that is the pointer the
// original pushes.
//
// The original guards the frame against being null before it takes the link
// back out of it -- `neg; sbb; and` around the subtraction of eight. It cannot
// be: the link came off a live list. The guarded value is the node again, and
// that is what goes on the second list.
template <unsigned Free, unsigned Used, unsigned Mark, auto Text>
void* NFS_THISCALL TakeFrame(void* self) {
    Link* const pool = LinkAt(self, Free);
    if (pool->next == pool) {
        ::nfs::CodeAt<int(const char*)>(0x00862d36u)(
            reinterpret_cast<const char*>(Text.Address()));
        return nullptr;
    }
    Link* const node = PopFront(pool);
    void* const frame = reinterpret_cast<unsigned char*>(node) - 8;
    PushBack(LinkAt(self, Used), node);
    At<unsigned>(frame, 0x10) = Mark;
    return frame;
}

// The VP6 codec goes away: both frame lists are drained, the decoder's own
// state is torn down, and the two heads are left holding the value the class
// uses for "gone".
void* NFS_THISCALL Destruct_7f9f29(void* self) {
    auto* const obj = static_cast<nfs::video::Class_008C2850*>(self);
    obj->field_0 = NFS_AT_INT(rdata_008C27E8, __builtin_offsetof(::nfs::copy::Rdata_008C27E8, field_68));
    DrainList<0x007fa354u>(LinkAt(self, 0x24));
    DrainList<0x007fa354u>(LinkAt(self, 0x2c));
    ::nfs::video::Vp6FrameDecoder::TeardownStorage(
        reinterpret_cast<::nfs::video::Vp6FrameStorage**>(
            static_cast<unsigned char*>(self) + 4));
    // 0x007FBB7B is a lone `ret` the linker folded an empty body on to. The
    // call is in the original and does nothing; it is here for the same reason.
    CodeAt<void()>(0x007fbb7bu)();
    LinkAt(self, 0x2c)->next = reinterpret_cast<Link*>(7);
    LinkAt(self, 0x2c)->prev = reinterpret_cast<Link*>(7);
    LinkAt(self, 0x24)->next = reinterpret_cast<Link*>(7);
    LinkAt(self, 0x24)->prev = reinterpret_cast<Link*>(7);
    obj->field_0 = NFS_AT_INT(rdata_008C279C, 0xc);
    return self;
}

// The same for the MAD codec, whose lists sit eight bytes lower and whose
// frames go back to a release of its own. It has no decoder state to tear down.
void NFS_THISCALL Destruct_7fa64e(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT_INT(rdata_008C28D0, __builtin_offsetof(::nfs::copy::Rdata_008C28D0, field_60));
    DrainList<0x007faa42u>(LinkAt(self, 0x20));
    DrainList<0x007faa42u>(LinkAt(self, 0x28));
    LinkAt(self, 0x28)->next = reinterpret_cast<Link*>(7);
    LinkAt(self, 0x28)->prev = reinterpret_cast<Link*>(7);
    LinkAt(self, 0x20)->next = reinterpret_cast<Link*>(7);
    LinkAt(self, 0x20)->prev = reinterpret_cast<Link*>(7);
    At<unsigned>(self, 0x0) = NFS_AT_INT(rdata_008C279C, 0xc);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using Report_7f823dFn = decltype(::nfs::shape22::Report_7f823d);

// A MAD codec of its own: 0x34 bytes out of the reporting allocator, then the
// constructor on top of them. Nothing allocated means nothing constructed.
void* Create_7fa9a6() {
    void* const block = reinterpret_cast<void*>(
        ::nfs::Named<Report_7f823dFn>(&::nfs::shape22::Report_7f823d)(reinterpret_cast<void*>(0x34)));
    if (block == nullptr) {
        return nullptr;
    }
    return ::nfs::Named<void* NFS_THISCALL(void*)>(&::nfs::video::Construct_7fa62e)(block);
}

// A link takes itself out of whatever list it is in and answers the frame it
// belongs to. Nothing in the image calls it -- every use of it was inlined --
// but the body stands on its own and ends where the next one begins.
void* NFS_THISCALL UnlinkSelf_7fa9d0(void* self) {
    Link* const node = static_cast<Link*>(self);
    Link* const next = node->next;
    Link* const prev = node->prev;
    prev->next = next;
    next->prev = prev;
    node->next = reinterpret_cast<Link*>(0xb);
    node->prev = reinterpret_cast<Link*>(0xb);
    return reinterpret_cast<unsigned char*>(node) - 8;
}

// Which tags the two codecs answer to. The first knows one, the second two, and
// the third reads its three out of the string that holds them end to end.
bool Accepts_7faac2(unsigned tag) { return tag == 0x4d566864u; }

bool Accepts_7faad1(unsigned tag) {
    return tag == 0x4d563046u || tag == 0x4d56304bu;
}

bool Accepts_7faaee(unsigned tag) {
    const unsigned* probe = ::nfs::OpaqueAt<unsigned>(NFS_AT(rdata_008C2948));
    for (unsigned left = 3; left != 0; --left, ++probe) {
        if (*probe == tag) {
            return true;
        }
    }
    return false;
}

// One Huffman symbol out of the shift register: the top six bits index a table
// of packed pairs, the low byte of the entry says how many bits the symbol
// really was, and the rest of it is the symbol. The refill runs on the count,
// not on the entry, which is why the entry has to survive the call.
int Step_7fad2d() {
    const unsigned index = *reinterpret_cast<const unsigned*>(NFS_AT(bss_009C0A30)) >> 26;
    const int entry = MadDecoderTables::Symbols()[index];
    CodeAt<void NFS_FASTCALL(unsigned)>(0x007facf0u)(
        static_cast<unsigned>(entry) & 0xffu);
    return entry >> 22;
}

// Eight rows of eight cells, every one of them the same word out of the image,
// with the stride between rows given in cells. The second register of the
// convention is not used: the original overwrites it with the row count before
// it reads anything.
void NFS_REGPARM3 FillBlock_7fad4f(void* destination, unsigned,
                                   unsigned stride) {
    unsigned char* row = static_cast<unsigned char*>(destination);
    const unsigned step = stride * 4;
    for (unsigned left = 8; left != 0; --left) {
        const unsigned value = *reinterpret_cast<const unsigned*>(NFS_AT(data_00909FCC));
        At<unsigned>(row, 0x00) = value;
        At<unsigned>(row, 0x04) = value;
        At<unsigned>(row, 0x08) = value;
        At<unsigned>(row, 0x0c) = value;
        At<unsigned>(row, 0x10) = value;
        At<unsigned>(row, 0x14) = value;
        At<unsigned>(row, 0x18) = value;
        At<unsigned>(row, 0x1c) = value;
        row += step;
    }
}

// Eight rows of eight bytes biased and moved into the top half of a word each.
// The destination step is what separates the two copies: one leaves a second
// block's worth of room between rows, the other does not.
template <unsigned DestinationStep>
void NFS_REGPARM3 ExpandBlock(const unsigned char* source, unsigned bias,
                              void* destination, unsigned sourceStep) {
    unsigned char* row = static_cast<unsigned char*>(destination);
    for (unsigned left = 8; left != 0; --left) {
        At<unsigned>(row, 0x00) = (source[0] + bias) << 16;
        At<unsigned>(row, 0x04) = (source[1] + bias) << 16;
        At<unsigned>(row, 0x08) = (source[2] + bias) << 16;
        At<unsigned>(row, 0x0c) = (source[3] + bias) << 16;
        At<unsigned>(row, 0x10) = (source[4] + bias) << 16;
        At<unsigned>(row, 0x14) = (source[5] + bias) << 16;
        At<unsigned>(row, 0x18) = (source[6] + bias) << 16;
        At<unsigned>(row, 0x1c) = (source[7] + bias) << 16;
        source += sourceStep;
        row += DestinationStep;
    }
}

// The top half of every word of a block through the clamp table, one byte out
// per word in. Nine bits of index reach the table, which is 512 entries wide
// and holds the value already limited to -128..127 and shifted back up by 128.
// The two copies differ only in how wide the block is; the source step follows
// from that, four bytes per cell.
template <unsigned Width>
void NFS_REGPARM3 ClampBlock(void* destination, unsigned, const void* source,
                             unsigned destinationStep) {
    const unsigned char* limit = MadDecoderTables::Saturation();
    unsigned char* out = static_cast<unsigned char*>(destination);
    const unsigned char* in = static_cast<const unsigned char*>(source);
    constexpr unsigned kCellBytes = sizeof(uint32_t);
    constexpr unsigned kHighWordOffset = sizeof(uint16_t);
    for (unsigned left = Width; left != 0; --left) {
        for (unsigned cell = 0; cell != Width; ++cell) {
            unsigned short clampBits;
            __builtin_memcpy(&clampBits,
                reinterpret_cast<const void*>(reinterpret_cast<unsigned>(in) +
                    kHighWordOffset + kCellBytes * cell), sizeof clampBits);
            const unsigned index = clampBits & 0x1ffu;
            out[cell] = limit[index];
        }
        in = reinterpret_cast<const unsigned char*>(
            reinterpret_cast<unsigned>(in) + kCellBytes * Width);
        out += destinationStep;
    }
}

// The bitstream is opened: the first two halfwords go into the shift register,
// the cursor moves past them, and the quantiser tables are rebuilt for the
// scale this frame carries. The clamp table is built first if nobody has built
// it yet.
//
// Both of the caller's own argument slots are used as scratch by the original
// once it has read them; they are locals here.
void Begin_7fb060(const unsigned short* stream, unsigned state, int scale) {
    if (MadDecoderTables::ReadyFlag() == 0) {
        // Ours now (BuildDecoderTables_7fab21) -- CodeAt, not OriginalAt.
        ::nfs::Named<void()>(&::nfs::video::BuildDecoderTables_7fab21)();
    }
    const unsigned high = stream[0];
    const unsigned low = stream[1];
    MadBitstreamCursor() = stream + 2;
    *reinterpret_cast<unsigned*>(NFS_AT(bss_009C0A30)) = (high << 16) | low;
    *reinterpret_cast<unsigned*>(NFS_AT(bss_009BFE28)) = 0x20;
    *reinterpret_cast<unsigned*>(NFS_AT(bss_009C123C)) = state;
    auto& scales = MadBlockWorkspace().coefficientScales;
    scales[0] =
        FixedMul(0x80000, *reinterpret_cast<const int*>(NFS_AT(data_0090A0CC)));

    const int* base = ::nfs::OpaqueAt<const int>(NFS_AT(data_0090A0D0));
    const int* factor = ::nfs::OpaqueAt<const int>(NFS_AT(rdata_008C374C));
    for (unsigned coefficient = 1; coefficient < MadWorkspace::CoefficientCount;
         ++coefficient, ++base, ++factor) {
        scales[coefficient] = FixedMul((*factor * scale) << 13, *base);
    }
}

// Not taken, and why.
//
// 0x007F91BD, 0x007F9227, 0x007F92CD, 0x007F939E and 0x007F9420 are the MMX
// bodies of the same converter Pack_7f9173 is the plain one of. They are
// hand-written packed arithmetic that leaves the tag word dirty on purpose --
// their caller issues the `emms` for all five -- and they carry the saturation
// of `paddusb` and `packuswb` in places where a wrong lane is a wrong colour
// rather than a fault. Intrinsics would give the same names to the operations
// but no hold over the order or the register discipline, and no check in the
// tree looks inside a body that only makes pixels.
//
// 0x007F94CC takes its argument in edi: its two callers set edi and nothing
// else before the call. No macro in core/original.h says that.
//
// 0x007F9533 is left for the same reason: the first thing it does is call
// 0x007F94CC with edi set to one, and our side cannot make that call.
//
// 0x007F9B09 forwards through a table slot with no other path out of it, so
// nothing in the body says what the slot answers with. Its two neighbours here
// are taken because each of them has a second path that does say.
//
// 0x007F9C90 is three bytes, `mov eax,[ecx]; ret`, and 0x007F9C93 is a live
// prologue. Five bytes of jump would land in the middle of it.
//
// 0x007FACF0 is the refill of the shift register and the original never writes
// edx in it. 0x007FAD2D, which is taken above, calls it and carries the table
// entry through the call in edx; leaving the refill to the original keeps that
// true for the original's own copy of the caller as well.

}  // namespace nfs::video

NFS_BIND_CODE(0x007f9173, nfs::video::Pack_7f9173);
NFS_DIAGNOSTIC_CODE(0x007f9173, nfs::video::Pack_7f9173);
NFS_BIND_CODE(0x007f992c, nfs::video::Round_7f992c);
NFS_DIAGNOSTIC_CODE(0x007f992c, nfs::video::Round_7f992c);
NFS_BIND_CODE(0x007f996a, nfs::video::FillTables_7f996a);
NFS_DIAGNOSTIC_CODE(0x007f996a, nfs::video::FillTables_7f996a);
NFS_BIND_CODE(0x007f9aad, nfs::video::AskCount_7f9aad);
NFS_DIAGNOSTIC_CODE(0x007f9aad, nfs::video::AskCount_7f9aad);
NFS_BIND_CODE(0x007f9abe, nfs::video::AskRate_7f9abe);
NFS_DIAGNOSTIC_CODE(0x007f9abe, nfs::video::AskRate_7f9abe);
NFS_BIND_CODE(0x007f9b6e, nfs::video::StoreFour_7f9b6e);
NFS_DIAGNOSTIC_CODE(0x007f9b6e, nfs::video::StoreFour_7f9b6e);
NFS_BIND_CODE(0x007f9bf3, nfs::video::SetBoundField<0x18>);
NFS_DIAGNOSTIC_CODE(0x007f9bf3, nfs::video::SetBoundField<0x18>);
NFS_BIND_CODE(0x007f9c08, nfs::video::SetBoundField<0x1c>);
NFS_DIAGNOSTIC_CODE(0x007f9c08, nfs::video::SetBoundField<0x1c>);
NFS_BIND_CODE(0x007f9d53, nfs::video::ReadTag<0x4d56304bu>);
NFS_DIAGNOSTIC_CODE(0x007f9d53, nfs::video::ReadTag<0x4d56304bu>);
NFS_BIND_CODE(0x007f9db7, nfs::video::CreateFrame<3, true>);
NFS_DIAGNOSTIC_CODE(0x007f9db7, nfs::video::CreateFrame<3, true>);
NFS_BIND_CODE(0x007fa486, nfs::video::CreateFrame<1, false>);
NFS_DIAGNOSTIC_CODE(0x007fa486, nfs::video::CreateFrame<1, false>);
NFS_BIND_CODE(0x007f9e28, nfs::video::ReleaseSurface_7f9e28);
NFS_DIAGNOSTIC_CODE(0x007f9e28, nfs::video::ReleaseSurface_7f9e28);
NFS_BIND_CODE(0x007fa4f4, nfs::video::ReleaseSurface_7f9e28);
NFS_DIAGNOSTIC_CODE(0x007fa4f4, nfs::video::ReleaseSurface_7f9e28);
NFS_BIND_CODE(0x007f9e82, nfs::video::TakeFrame<0x2c, 0x24, 1, NFS_COPY_LOCATION(rdata_008C27E8)>);
NFS_DIAGNOSTIC_CODE(0x007f9e82, nfs::video::TakeFrame<0x2c, 0x24, 1, NFS_COPY_LOCATION(rdata_008C27E8)>);
NFS_BIND_CODE(0x007f9f29, nfs::video::Destruct_7f9f29);
NFS_DIAGNOSTIC_CODE(0x007f9f29, nfs::video::Destruct_7f9f29);
NFS_BIND_CODE(0x007fa64e, nfs::video::Destruct_7fa64e);
NFS_DIAGNOSTIC_CODE(0x007fa64e, nfs::video::Destruct_7fa64e);
NFS_BIND_CODE(0x007fa9a6, nfs::video::Create_7fa9a6);
NFS_DIAGNOSTIC_CODE(0x007fa9a6, nfs::video::Create_7fa9a6);
NFS_BIND_CODE(0x007fa9d0, nfs::video::UnlinkSelf_7fa9d0);
NFS_DIAGNOSTIC_CODE(0x007fa9d0, nfs::video::UnlinkSelf_7fa9d0);
NFS_BIND_CODE(0x007faac2, nfs::video::Accepts_7faac2);
NFS_DIAGNOSTIC_CODE(0x007faac2, nfs::video::Accepts_7faac2);
NFS_BIND_CODE(0x007faad1, nfs::video::Accepts_7faad1);
NFS_DIAGNOSTIC_CODE(0x007faad1, nfs::video::Accepts_7faad1);
NFS_BIND_CODE(0x007faaee, nfs::video::Accepts_7faaee);
NFS_DIAGNOSTIC_CODE(0x007faaee, nfs::video::Accepts_7faaee);
NFS_BIND_CODE(0x007fad2d, nfs::video::Step_7fad2d);
NFS_DIAGNOSTIC_CODE(0x007fad2d, nfs::video::Step_7fad2d);
NFS_BIND_CODE(0x007fad4f, nfs::video::FillBlock_7fad4f);
NFS_DIAGNOSTIC_CODE(0x007fad4f, nfs::video::FillBlock_7fad4f);
NFS_BIND_CODE(0x007fada4, nfs::video::ExpandBlock<0x40>);
NFS_DIAGNOSTIC_CODE(0x007fada4, nfs::video::ExpandBlock<0x40>);
NFS_BIND_CODE(0x007fae17, nfs::video::ExpandBlock<0x20>);
NFS_DIAGNOSTIC_CODE(0x007fae17, nfs::video::ExpandBlock<0x20>);
NFS_BIND_CODE(0x007fae8a, nfs::video::ClampBlock<16>);
NFS_DIAGNOSTIC_CODE(0x007fae8a, nfs::video::ClampBlock<16>);
NFS_BIND_CODE(0x007fafb9, nfs::video::ClampBlock<8>);
NFS_DIAGNOSTIC_CODE(0x007fafb9, nfs::video::ClampBlock<8>);
NFS_BIND_CODE(0x007fb060, nfs::video::Begin_7fb060);
NFS_DIAGNOSTIC_CODE(0x007fb060, nfs::video::Begin_7fb060);
