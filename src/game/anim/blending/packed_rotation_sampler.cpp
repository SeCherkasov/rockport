#include "game/anim/blending/rotation_sampler.h"
#include "game/anim/blending/reverse_sample_policy.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/calculation.h"
#include <cstring>
#include <type_traits>
namespace nfs::anim { namespace {
template<class T>T ClipAt(const RotationClipView* clip,unsigned offset) {
 if constexpr(std::is_pointer_v<T>) {return offset==8?reinterpret_cast<T>(clip->times):reinterpret_cast<T>(clip->channelIds);}
 else {T value;std::memcpy(&value,clip->header+offset,sizeof value);return value;}
}
bool Wanted(const unsigned* mask,unsigned id){return (mask[id>>5]&(1u<<(id&31)))!=0;}
void CopySlot(const void* from,void* to){std::memcpy(to,from,16);}
template<class Real,bool Reverse>void Step(void* input,const unsigned char* packed,const RotationClipView* clip,int from,int to,void* buffer,const unsigned* mask) {
 auto& state=*static_cast<PackedRotationSampler*>(input);const unsigned count=clip->header[6];
 const unsigned char* cursor=packed+3*((from+2)*count)-(Reverse?3:0);
 if(Reverse?from-1<to:from>=to)return;
 for(int frame=Reverse?from-to:to-from;frame;--frame)for(unsigned n=0;n<count;++n){
  const unsigned part=Reverse?count-1-n:n;
  if(Wanted(mask,clip->channelIds[part])){float delta[4];math::UnpackSixBitQuad(cursor,state.quantization+8*part,delta);float* sum=static_cast<float*>(buffer)+4*part;
   for(unsigned axis=0;axis<4;++axis)sum[axis]=Reverse?Real(sum[axis])-Real(delta[axis]):Real(sum[axis])+Real(delta[axis]);
  }
  cursor+=Reverse?-3:3;
 }
}
template<class Real>void Advance(void* input,const RotationClipView* clip,int key,int block,int fraction,const unsigned* mask){
 auto& state=*static_cast<PackedRotationSampler*>(input);if(key==state.cachedNext)return;
 const int shifted=key>>clip->header[16];const unsigned count=clip->header[6];const unsigned char* cursor=state.frames+state.frameStride*shifted;
 if(shifted!=block){for(unsigned part=0;part<count;++part){if(Wanted(mask,clip->channelIds[part]))math::UnpackTwelveBitQuad(cursor,reinterpret_cast<float*>(state.next)+4*part);cursor+=6;}}
 else {cursor+=3*((fraction+2)*count);for(unsigned part=0;part<count;++part){if(Wanted(mask,clip->channelIds[part])){float delta[4];math::UnpackSixBitQuad(cursor,state.quantization+8*part,delta);for(unsigned axis=0;axis<4;++axis)reinterpret_cast<float*>(state.next)[4*part+axis]=Real(delta[axis])+Real(reinterpret_cast<float*>(state.decoded)[4*part+axis]);}cursor+=3;}}
 state.cachedNext=key;
}
template<class Real>struct PackedAlgorithm {
static void Prime(const void* source,void* result){math::UnpackTwelveBitQuad(source,static_cast<float*>(result));}
static void Blend(const void* from,const void* to,void* result,float fraction){math::LerpFourAndNormalise(static_cast<const float*>(from),static_cast<const float*>(to),static_cast<float*>(result),fraction);}
static unsigned char Run(void* self, float time, void* output,
                                         const unsigned* mask) {
    auto* const obj = static_cast<PackedRotationSampler*>(self);
    if (mask != obj->lastMask) {
        obj->cachedKey = -1;
        obj->cachedNext = -1;
        obj->lastMask = mask;
    }

    auto* const clip = obj->clip;
    unsigned char* const ids = ClipAt<unsigned char*>(clip, 0x0c);
    unsigned char* const slots = static_cast<unsigned char*>(output) + 0x10;

    if (ClipAt<unsigned char>(clip, 0x06) != 0) {
        const int key = ::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(time));
        unsigned short* const times = ClipAt<unsigned short*>(clip, 0x08);

        int index;
        if (times == nullptr) {
            if (key < 0) {
                index = 0;
            } else {
                const int keys = ClipAt<unsigned short>(clip, 0x04);
                index = (key < keys) ? key : (keys - 1);
            }
        } else if (key < static_cast<int>(times[0])) {
            index = 0;
        } else {
            int cursor = obj->cachedKey;
            cursor = (cursor < 1) ? 0 : (cursor - 1);
            unsigned short* walk = times + cursor;
            if (static_cast<int>(*walk) > key) {
                while (cursor > 0) {
                    if (static_cast<int>(*walk) <= key) {
                        break;
                    }
                    --cursor;
                    --walk;
                }
            } else {
                const int last = static_cast<int>(ClipAt<unsigned short>(clip, 0x04)) - 2;
                if (cursor < last) {
                    ++walk;
                    for (;;) {
                        if (static_cast<int>(*walk) > key) {
                            break;
                        }
                        ++cursor;
                        ++walk;
                        if (cursor >= last) {
                            break;
                        }
                    }
                }
            }
            index = cursor + 1;
        }

        const int shift = ClipAt<unsigned char>(clip, 0x10);
        const int fieldMask = static_cast<int>(0x7fffffffu >> (31 - shift));
        const int frame = index >> shift;
        const int fraction = fieldMask & index;
        const int cached = obj->cachedKey;
        const int cachedFrame = cached >> shift;
        const int next = index + 1;

        bool stepped = true;
        if (obj->cachedNext == index) {
            void* const first = obj->next;
            void* const second = obj->decoded;
            obj->next = static_cast<unsigned char*>(second);
            obj->decoded = static_cast<unsigned char*>(first);
            obj->cachedNext = cached;
            stepped = false;
        }

        if (stepped) {
            if (cached == next) {
                unsigned offset = 0;
                int taken = 0;
                if (ClipAt<unsigned char>(clip, 0x06) != 0) {
                    do {
                        CopySlot(obj->decoded + offset,
                                 obj->next + offset);
                        ++taken;
                        offset += 0x10;
                    } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
                }
                obj->cachedNext = obj->cachedKey;
            }

            unsigned char* const base =
                obj->frames + obj->frameStride * frame;

            bool rewound = false;
            if (index < cached) {
                rewound = ::nfs::anim::AllowCachedFrameWhenRewinding() == 0;
            }

            int from = 0;
            if (cached != -1 && frame == cachedFrame && !rewound) {
                from = cached & fieldMask;
            } else if (ClipAt<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                unsigned char* cursor = base;
                int taken = 0;
                do {
                    const unsigned id = ids[taken];
                    if (Wanted(mask, id)) {
                        Prime(
                            cursor, obj->decoded + offset);
                    }
                    offset += 0x10;
                    ++taken;
                    cursor += 6;
                } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
            }

            if (from < fraction) {
                Step<Real,false>(self, base, clip, from,
                                                   fraction,
                                                   obj->decoded, mask);
            } else if (from > fraction) {
                Step<Real,true>(self, base, clip, from,
                                                   fraction,
                                                   obj->decoded, mask);
            }
        }

        obj->cachedKey = index;

        bool exact;
        float blend = 0.0f;
        if (times == nullptr) {
            exact = static_cast<Real>(time) == static_cast<Real>(key);
            if (!exact) {
                volatile float rounded = static_cast<float>(
                    static_cast<Real>(time) -
                    static_cast<Real>(key));
                blend = rounded;
            }
        } else if (index == 0) {
            exact = static_cast<Real>(time) ==
                    static_cast<Real>(0.0f);
            if (!exact) {
                const int first = times[0];
                volatile float rounded = static_cast<float>(
                    static_cast<Real>(time) /
                    static_cast<Real>(first));
                blend = rounded;
            }
        } else {
            const int low = times[index - 1];
            exact = static_cast<Real>(time) == static_cast<Real>(low);
            if (!exact) {
                const int high = times[index];
                volatile float rounded = static_cast<float>(
                    (static_cast<Real>(time) -
                     static_cast<Real>(low)) /
                    (static_cast<Real>(high) -
                     static_cast<Real>(low)));
                blend = rounded;
            }
        }

        const bool interpolate =
            !exact && index < static_cast<int>(ClipAt<unsigned short>(clip, 0x04)) - 1;

        if (interpolate) {
            Advance<Real>(self, clip, next, frame,
                                                   fraction, mask);
            if (ClipAt<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                int taken = 0;
                do {
                    const unsigned id = ids[taken];
                    if (Wanted(mask, id)) {
                        Blend(
                            obj->decoded + offset,
                            obj->next + offset,
                            slots + id * 0x30, blend);
                    }
                    offset += 0x10;
                    ++taken;
                } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
            }
        } else if (ClipAt<unsigned char>(clip, 0x06) != 0) {
            unsigned offset = 0;
            int taken = 0;
            do {
                const unsigned id = ids[taken];
                if (Wanted(mask, id)) {
                    CopySlot(obj->decoded + offset,
                             slots + id * 0x30);
                }
                offset += 0x10;
                ++taken;
            } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
        }
    }

    if (ClipAt<unsigned char>(clip, 0x07) != 0) {
        unsigned offset = 0;
        int taken = 0;
        do {
            unsigned char* const table = obj->clip->secondaryIds;
            const unsigned id = table[taken];
            if (Wanted(mask, id)) {
                Prime(
                    obj->clip->secondaryRecords + offset,
                    slots + id * 0x30);
            }
            offset += 6;
            ++taken;
        } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x07)));
    }

    return 1;
}


};
}
unsigned char SamplePackedRotation(PackedRotationSampler& state,float time,void* pose,const unsigned* mask){return math::WithPrecision([&]<class Real>(){return PackedAlgorithm<Real>::Run(&state,time,pose,mask);});}
}
