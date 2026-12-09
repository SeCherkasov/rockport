#include "game/audio/vehicle/native_engine_graph.h"
#include "game/math/calculation.h"
#include "platform/fp_environment.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <stdexcept>
namespace nfs::audio {
namespace {
int EngineWaveAt(int angle) {
    static constexpr unsigned short quarter[]{
#include "game/audio/voices/audio_quarter_wave.inc"
    };
    const unsigned quadrant=(unsigned(angle)>>8)&3,step=unsigned(angle)&255;
    const int value=quarter[(quadrant&1)?256-step:step];
    return quadrant>=2?-value:value;
}
}
namespace {
enum class EngineNodeKind {Trigger,Inputs,Room,Latch,Sum,Add,Subtract,Multiply,Divide,
    Min,Max,Oscillator,Curve,Triple,Ramp,Pick,Destroy,Mux,Product,Any,Player};
unsigned Word(std::span<const unsigned char> data,unsigned at) {
    if(at>data.size()||data.size()-at<4)throw std::runtime_error("truncated CAR graph template");
    return unsigned(data[at])|unsigned(data[at+1])<<8|unsigned(data[at+2])<<16|unsigned(data[at+3])<<24;
}
}
// Typed CAR graph schema and connections, transcribed from its AEMS owner.
constexpr EngineNodeKind kEngineNodes[]{
    EngineNodeKind::Trigger, // node0
    EngineNodeKind::Inputs, // node1
    EngineNodeKind::Room, // node2
    EngineNodeKind::Room, // node3
    EngineNodeKind::Latch, // node4
    EngineNodeKind::Latch, // node5
    EngineNodeKind::Sum, // node6
    EngineNodeKind::Add, // node7
    EngineNodeKind::Oscillator, // node8
    EngineNodeKind::Oscillator, // node9
    EngineNodeKind::Oscillator, // node10
    EngineNodeKind::Room, // node11
    EngineNodeKind::Room, // node12
    EngineNodeKind::Multiply, // node13
    EngineNodeKind::Divide, // node14
    EngineNodeKind::Triple, // node15
    EngineNodeKind::Sum, // node16
    EngineNodeKind::Multiply, // node17
    EngineNodeKind::Divide, // node18
    EngineNodeKind::Divide, // node19
    EngineNodeKind::Multiply, // node20
    EngineNodeKind::Multiply, // node21
    EngineNodeKind::Multiply, // node22
    EngineNodeKind::Divide, // node23
    EngineNodeKind::Divide, // node24
    EngineNodeKind::Divide, // node25
    EngineNodeKind::Curve, // node26
    EngineNodeKind::Room, // node27
    EngineNodeKind::Curve, // node28
    EngineNodeKind::Room, // node29
    EngineNodeKind::Curve, // node30
    EngineNodeKind::Room, // node31
    EngineNodeKind::Curve, // node32
    EngineNodeKind::Room, // node33
    EngineNodeKind::Triple, // node34
    EngineNodeKind::Curve, // node35
    EngineNodeKind::Add, // node36
    EngineNodeKind::Mux, // node37
    EngineNodeKind::Ramp, // node38
    EngineNodeKind::Triple, // node39
    EngineNodeKind::Curve, // node40
    EngineNodeKind::Oscillator, // node41
    EngineNodeKind::Latch, // node42
    EngineNodeKind::Pick, // node43
    EngineNodeKind::Oscillator, // node44
    EngineNodeKind::Room, // node45
    EngineNodeKind::Curve, // node46
    EngineNodeKind::Product, // node47
    EngineNodeKind::Ramp, // node48
    EngineNodeKind::Sum, // node49
    EngineNodeKind::Room, // node50
    EngineNodeKind::Sum, // node51
    EngineNodeKind::Add, // node52
    EngineNodeKind::Player, // node53
    EngineNodeKind::Latch, // node54
    EngineNodeKind::Latch, // node55
    EngineNodeKind::Any, // node56
    EngineNodeKind::Subtract, // node57
    EngineNodeKind::Room, // node58
    EngineNodeKind::Room, // node59
    EngineNodeKind::Min, // node60
    EngineNodeKind::Room, // node61
    EngineNodeKind::Sum, // node62
    EngineNodeKind::Mux, // node63
    EngineNodeKind::Add, // node64
    EngineNodeKind::Multiply, // node65
    EngineNodeKind::Divide, // node66
    EngineNodeKind::Multiply, // node67
    EngineNodeKind::Max, // node68
    EngineNodeKind::Room, // node69
    EngineNodeKind::Min, // node70
    EngineNodeKind::Room, // node71
    EngineNodeKind::Sum, // node72
    EngineNodeKind::Mux, // node73
    EngineNodeKind::Add, // node74
    EngineNodeKind::Multiply, // node75
    EngineNodeKind::Room, // node76
    EngineNodeKind::Min, // node77
    EngineNodeKind::Room, // node78
    EngineNodeKind::Sum, // node79
    EngineNodeKind::Mux, // node80
    EngineNodeKind::Add, // node81
    EngineNodeKind::Multiply, // node82
    EngineNodeKind::Subtract, // node83
    EngineNodeKind::Room, // node84
    EngineNodeKind::Min, // node85
    EngineNodeKind::Room, // node86
    EngineNodeKind::Sum, // node87
    EngineNodeKind::Mux, // node88
    EngineNodeKind::Add, // node89
    EngineNodeKind::Multiply, // node90
    EngineNodeKind::Divide, // node91
    EngineNodeKind::Subtract, // node92
    EngineNodeKind::Max, // node93
    EngineNodeKind::Sum, // node94
    EngineNodeKind::Subtract, // node95
    EngineNodeKind::Divide, // node96
    EngineNodeKind::Subtract, // node97
    EngineNodeKind::Max, // node98
    EngineNodeKind::Mux, // node99
    EngineNodeKind::Curve, // node100
    EngineNodeKind::Triple, // node101
    EngineNodeKind::Triple, // node102
    EngineNodeKind::Triple, // node103
    EngineNodeKind::Curve, // node104
    EngineNodeKind::Add, // node105
    EngineNodeKind::Mux, // node106
    EngineNodeKind::Ramp, // node107
    EngineNodeKind::Triple, // node108
    EngineNodeKind::Curve, // node109
    EngineNodeKind::Player, // node110
    EngineNodeKind::Sum, // node111
    EngineNodeKind::Subtract, // node112
    EngineNodeKind::Divide, // node113
    EngineNodeKind::Subtract, // node114
    EngineNodeKind::Max, // node115
    EngineNodeKind::Sum, // node116
    EngineNodeKind::Subtract, // node117
    EngineNodeKind::Room, // node118
    EngineNodeKind::Multiply, // node119
    EngineNodeKind::Divide, // node120
    EngineNodeKind::Max, // node121
    EngineNodeKind::Mux, // node122
    EngineNodeKind::Curve, // node123
    EngineNodeKind::Triple, // node124
    EngineNodeKind::Sum, // node125
    EngineNodeKind::Subtract, // node126
    EngineNodeKind::Room, // node127
    EngineNodeKind::Multiply, // node128
    EngineNodeKind::Divide, // node129
    EngineNodeKind::Max, // node130
    EngineNodeKind::Sum, // node131
    EngineNodeKind::Subtract, // node132
    EngineNodeKind::Divide, // node133
    EngineNodeKind::Subtract, // node134
    EngineNodeKind::Max, // node135
    EngineNodeKind::Mux, // node136
    EngineNodeKind::Curve, // node137
    EngineNodeKind::Triple, // node138
    EngineNodeKind::Triple, // node139
    EngineNodeKind::Triple, // node140
    EngineNodeKind::Curve, // node141
    EngineNodeKind::Add, // node142
    EngineNodeKind::Mux, // node143
    EngineNodeKind::Ramp, // node144
    EngineNodeKind::Triple, // node145
    EngineNodeKind::Curve, // node146
    EngineNodeKind::Player, // node147
    EngineNodeKind::Sum, // node148
    EngineNodeKind::Subtract, // node149
    EngineNodeKind::Room, // node150
    EngineNodeKind::Multiply, // node151
    EngineNodeKind::Divide, // node152
    EngineNodeKind::Max, // node153
    EngineNodeKind::Mux, // node154
    EngineNodeKind::Curve, // node155
    EngineNodeKind::Triple, // node156
    EngineNodeKind::Triple, // node157
    EngineNodeKind::Triple, // node158
    EngineNodeKind::Curve, // node159
    EngineNodeKind::Add, // node160
    EngineNodeKind::Mux, // node161
    EngineNodeKind::Ramp, // node162
    EngineNodeKind::Curve, // node163
    EngineNodeKind::Triple, // node164
    EngineNodeKind::Player, // node165
    EngineNodeKind::Subtract, // node166
    EngineNodeKind::Room, // node167
    EngineNodeKind::Room, // node168
    EngineNodeKind::Min, // node169
    EngineNodeKind::Room, // node170
    EngineNodeKind::Sum, // node171
    EngineNodeKind::Mux, // node172
    EngineNodeKind::Add, // node173
    EngineNodeKind::Multiply, // node174
    EngineNodeKind::Divide, // node175
    EngineNodeKind::Multiply, // node176
    EngineNodeKind::Max, // node177
    EngineNodeKind::Room, // node178
    EngineNodeKind::Min, // node179
    EngineNodeKind::Room, // node180
    EngineNodeKind::Sum, // node181
    EngineNodeKind::Mux, // node182
    EngineNodeKind::Add, // node183
    EngineNodeKind::Multiply, // node184
    EngineNodeKind::Subtract, // node185
    EngineNodeKind::Room, // node186
    EngineNodeKind::Room, // node187
    EngineNodeKind::Min, // node188
    EngineNodeKind::Room, // node189
    EngineNodeKind::Sum, // node190
    EngineNodeKind::Mux, // node191
    EngineNodeKind::Add, // node192
    EngineNodeKind::Multiply, // node193
    EngineNodeKind::Divide, // node194
    EngineNodeKind::Multiply, // node195
    EngineNodeKind::Max, // node196
    EngineNodeKind::Subtract, // node197
    EngineNodeKind::Room, // node198
    EngineNodeKind::Min, // node199
    EngineNodeKind::Room, // node200
    EngineNodeKind::Sum, // node201
    EngineNodeKind::Mux, // node202
    EngineNodeKind::Add, // node203
    EngineNodeKind::Multiply, // node204
    EngineNodeKind::Divide, // node205
    EngineNodeKind::Subtract, // node206
    EngineNodeKind::Max, // node207
    EngineNodeKind::Sum, // node208
    EngineNodeKind::Subtract, // node209
    EngineNodeKind::Divide, // node210
    EngineNodeKind::Subtract, // node211
    EngineNodeKind::Max, // node212
    EngineNodeKind::Mux, // node213
    EngineNodeKind::Curve, // node214
    EngineNodeKind::Triple, // node215
    EngineNodeKind::Triple, // node216
    EngineNodeKind::Triple, // node217
    EngineNodeKind::Curve, // node218
    EngineNodeKind::Add, // node219
    EngineNodeKind::Mux, // node220
    EngineNodeKind::Ramp, // node221
    EngineNodeKind::Triple, // node222
    EngineNodeKind::Curve, // node223
    EngineNodeKind::Player, // node224
    EngineNodeKind::Sum, // node225
    EngineNodeKind::Room, // node226
    EngineNodeKind::Subtract, // node227
    EngineNodeKind::Multiply, // node228
    EngineNodeKind::Divide, // node229
    EngineNodeKind::Max, // node230
    EngineNodeKind::Sum, // node231
    EngineNodeKind::Subtract, // node232
    EngineNodeKind::Room, // node233
    EngineNodeKind::Multiply, // node234
    EngineNodeKind::Divide, // node235
    EngineNodeKind::Max, // node236
    EngineNodeKind::Mux, // node237
    EngineNodeKind::Curve, // node238
    EngineNodeKind::Triple, // node239
    EngineNodeKind::Triple, // node240
    EngineNodeKind::Triple, // node241
    EngineNodeKind::Curve, // node242
    EngineNodeKind::Add, // node243
    EngineNodeKind::Mux, // node244
    EngineNodeKind::Ramp, // node245
    EngineNodeKind::Curve, // node246
    EngineNodeKind::Triple, // node247
    EngineNodeKind::Player, // node248
    EngineNodeKind::Sum, // node249
    EngineNodeKind::Subtract, // node250
    EngineNodeKind::Divide, // node251
    EngineNodeKind::Subtract, // node252
    EngineNodeKind::Max, // node253
    EngineNodeKind::Mux, // node254
    EngineNodeKind::Curve, // node255
    EngineNodeKind::Triple, // node256
    EngineNodeKind::Triple, // node257
    EngineNodeKind::Triple, // node258
    EngineNodeKind::Curve, // node259
    EngineNodeKind::Add, // node260
    EngineNodeKind::Mux, // node261
    EngineNodeKind::Ramp, // node262
    EngineNodeKind::Triple, // node263
    EngineNodeKind::Curve, // node264
    EngineNodeKind::Player, // node265
    EngineNodeKind::Sum, // node266
    EngineNodeKind::Subtract, // node267
    EngineNodeKind::Divide, // node268
    EngineNodeKind::Subtract, // node269
    EngineNodeKind::Max, // node270
    EngineNodeKind::Mux, // node271
    EngineNodeKind::Curve, // node272
    EngineNodeKind::Triple, // node273
    EngineNodeKind::Triple, // node274
    EngineNodeKind::Triple, // node275
    EngineNodeKind::Curve, // node276
    EngineNodeKind::Add, // node277
    EngineNodeKind::Mux, // node278
    EngineNodeKind::Ramp, // node279
    EngineNodeKind::Triple, // node280
    EngineNodeKind::Curve, // node281
    EngineNodeKind::Player, // node282
    EngineNodeKind::Destroy, // node283
};
void NativeEngineGraph::Step(){
    auto& g=core_;unsigned result=0,other=0;
    result=g.Take(p(0));
    g.W(p(56)+0x4,result);
    result=g.U(p(1)+0x14);
    g.W(p(2)+0x8,result);
    result=g.U(p(1)+0x18);
    g.W(p(12)+0x4,result);
    result=g.U(p(1)+0x20);
    g.W(p(11)+0x4,result);
    result=g.U(p(1)+0x28);
    g.W(p(49)+0x8,result);
    result=g.U(p(1)+0x2c);
    g.W(p(10)+0xc,result);
    result=g.U(p(1)+0x30);
    g.W(p(10)+0x8,result);
    result=g.U(p(1)+0x34);
    g.W(p(9)+0xc,result);
    result=g.U(p(1)+0x38);
    g.W(p(9)+0x8,result);
    result=g.U(p(1)+0x3c);
    g.W(p(8)+0xc,result);
    result=g.U(p(1)+0x40);
    g.W(p(8)+0x8,result);
    result=g.U(p(1)+0x44);
    g.W(p(3)+0x8,result);
    result=g.U(p(1)+0x48);
    g.W(p(51)+0x8,result);
    result=g.U(p(1)+0x4c);
    g.W(p(52),result);
    result=g.U(p(1)+0x50);
    SetPlayerParameter(p(224),3,std::bit_cast<int>(result));
    SetPlayerParameter(p(282),3,std::bit_cast<int>(result));
    SetPlayerParameter(p(265),3,std::bit_cast<int>(result));
    SetPlayerParameter(p(248),3,std::bit_cast<int>(result));
    SetPlayerParameter(p(53),3,std::bit_cast<int>(result));
    SetPlayerParameter(p(165),3,std::bit_cast<int>(result));
    SetPlayerParameter(p(147),3,std::bit_cast<int>(result));
    SetPlayerParameter(p(110),3,std::bit_cast<int>(result));
    result=g.U(p(1)+0x54);
    g.W(p(7),result);
    result=g.U(p(1)+0x5c);
    g.W(p(94)+0x8,result);
    g.W(p(125)+0x8,result);
    g.W(p(208)+0xc,result);
    g.W(p(225)+0x8,result);
    result=g.U(p(1)+0x60);
    g.W(p(131)+0x8,result);
    g.W(p(148)+0x8,result);
    g.W(p(6)+0xc,result);
    g.W(p(266)+0xc,result);
    result=g.U(p(1)+0x64);
    g.W(p(111)+0x8,result);
    g.W(p(116)+0x8,result);
    g.W(p(231)+0xc,result);
    g.W(p(249)+0xc,result);
    result=g.U(p(1)+0x68);
    g.W(p(47)+0x8,result);
    result=g.U(p(1)+0x6c);
    g.W(p(44)+0xc,result);
    result=g.U(p(1)+0x78);
    g.W(p(34)+0x4,result);
    result=g.Room(p(2));
    g.W(p(55)+0x14,result);
    g.W(p(54)+0x14,result);
    result=g.Room(p(3));
    g.W(p(4)+0x14,result);
    g.W(p(5)+0x14,result);
    result=g.Latch(p(4));
    g.W(p(56)+0x14,result);
    result=g.Latch(p(5));
    g.W(p(56)+0x10,result);
    result=g.Sum(p(6));
    g.W(p(185)+0x4,result);
    g.W(p(187)+0x8,result);
    result=g.U(p(7));
    result+=g.U(p(7)+0x4);
    g.W(p(15)+0x4,result);
    result=Oscillator(p(8));
    g.W(p(50)+0x8,result);
    result=Oscillator(p(9));
    g.W(p(12)+0x8,result);
    result=Oscillator(p(10));
    g.W(p(11)+0x8,result);
    result=g.Room(p(11));
    g.W(p(26)+0xc,result);
    g.W(p(28)+0xc,result);
    g.W(p(30)+0xc,result);
    g.W(p(32)+0xc,result);
    result=g.Room(p(12));
    g.W(p(13),result);
    g.W(p(57),result);
    g.W(p(60)+0x4,result);
    g.W(p(58)+0x4,result);
    g.W(p(126),result);
    g.W(p(70)+0x4,result);
    g.W(p(69)+0x4,result);
    g.W(p(117),result);
    g.W(p(85)+0x4,result);
    g.W(p(84)+0x4,result);
    g.W(p(149),result);
    g.W(p(77)+0x4,result);
    g.W(p(76)+0x4,result);
    g.W(p(166),result);
    g.W(p(169)+0x4,result);
    g.W(p(167)+0x4,result);
    g.W(p(227),result);
    g.W(p(179)+0x4,result);
    g.W(p(178)+0x4,result);
    g.W(p(232),result);
    g.W(p(199)+0x4,result);
    g.W(p(198)+0x4,result);
    g.W(p(185),result);
    g.W(p(188)+0x4,result);
    g.W(p(186)+0x4,result);
    result=g.U(p(13));
    result*=g.U(p(13)+0x4);
    g.W(p(14),result);
    result=Divide(p(14));
    g.W(p(15)+0x8,result);
    result=g.Triple(p(15));
    g.W(p(16)+0x8,result);
    result=g.Sum(p(16));
    g.W(p(25),result);
    g.W(p(24),result);
    g.W(p(22),result);
    g.W(p(20),result);
    g.W(p(18),result);
    g.W(p(19),result);
    g.W(p(21),result);
    g.W(p(23),result);
    g.W(p(17),result);
    result=g.U(p(17));
    result*=g.U(p(17)+0x4);
    SetPlayerParameter(p(282),0,std::bit_cast<int>(result));
    result=Divide(p(18));
    SetPlayerParameter(p(265),0,std::bit_cast<int>(result));
    result=Divide(p(19));
    SetPlayerParameter(p(248),0,std::bit_cast<int>(result));
    result=g.U(p(20));
    result*=g.U(p(20)+0x4);
    SetPlayerParameter(p(147),0,std::bit_cast<int>(result));
    result=g.U(p(21));
    result*=g.U(p(21)+0x4);
    SetPlayerParameter(p(224),0,std::bit_cast<int>(result));
    result=g.U(p(22));
    result*=g.U(p(22)+0x4);
    SetPlayerParameter(p(110),0,std::bit_cast<int>(result));
    result=Divide(p(23));
    result=Divide(p(24));
    result=Divide(p(25));
    SetPlayerParameter(p(165),0,std::bit_cast<int>(result));
    result=g.Curve(p(26));
    g.W(p(215)+0x8,result);
    g.W(p(27)+0x8,result);
    result=g.Room(p(27));
    g.W(p(101)+0x8,result);
    result=g.Curve(p(28));
    g.W(p(273)+0x8,result);
    g.W(p(29)+0x8,result);
    result=g.Room(p(29));
    g.W(p(138)+0x8,result);
    result=g.Curve(p(30));
    g.W(p(256)+0x8,result);
    g.W(p(31)+0x8,result);
    result=g.Room(p(31));
    g.W(p(156)+0x8,result);
    result=g.Curve(p(32));
    g.W(p(239)+0x8,result);
    g.W(p(33)+0x8,result);
    result=g.Room(p(33));
    g.W(p(124)+0x8,result);
    result=g.Triple(p(34));
    g.W(p(35)+0xc,result);
    g.W(p(39)+0x4,result);
    result=g.Curve(p(35));
    g.W(p(36),result);
    result=g.U(p(36));
    result+=g.U(p(36)+0x4);
    g.W(p(37)+0x4,result);
    result=Mux(p(37));
    g.W(p(38)+0x18,result);
    result=g.Ramp(p(38));
    g.W(p(39)+0x8,result);
    g.W(p(40)+0xc,result);
    result=g.Triple(p(39));
    SetPlayerParameter(p(53),2,std::bit_cast<int>(result));
    result=g.Curve(p(40));
    g.W(p(53)+0x18,result);
    result=Oscillator(p(41));
    g.W(p(42)+0x14,result);
    result=g.Latch(p(42));
    g.W(p(43)+0xc,result);
    result=g.Pick(p(43));
    g.W(p(44)+0x8,result);
    result=Oscillator(p(44));
    g.W(p(45)+0x8,result);
    result=g.Room(p(45));
    g.W(p(46)+0xc,result);
    result=g.Curve(p(46));
    g.W(p(47)+0x10,result);
    result=g.Product(p(47));
    g.W(p(48)+0x18,result);
    result=g.Ramp(p(48));
    SetPlayerParameter(p(224),6,std::bit_cast<int>(result));
    SetPlayerParameter(p(110),6,std::bit_cast<int>(result));
    SetPlayerParameter(p(282),6,std::bit_cast<int>(result));
    SetPlayerParameter(p(147),6,std::bit_cast<int>(result));
    SetPlayerParameter(p(165),6,std::bit_cast<int>(result));
    SetPlayerParameter(p(265),6,std::bit_cast<int>(result));
    SetPlayerParameter(p(248),6,std::bit_cast<int>(result));
    SetPlayerParameter(p(53),6,std::bit_cast<int>(result));
    result=g.Sum(p(49));
    g.W(p(50)+0x4,result);
    result=g.Room(p(50));
    g.W(p(216)+0x8,result);
    g.W(p(274)+0x8,result);
    g.W(p(257)+0x8,result);
    g.W(p(240)+0x8,result);
    g.W(p(102)+0x8,result);
    g.W(p(139)+0x8,result);
    g.W(p(157)+0x8,result);
    result=g.Sum(p(51));
    SetPlayerParameter(p(53),8,std::bit_cast<int>(result));
    SetPlayerParameter(p(165),8,std::bit_cast<int>(result));
    SetPlayerParameter(p(147),8,std::bit_cast<int>(result));
    SetPlayerParameter(p(110),8,std::bit_cast<int>(result));
    SetPlayerParameter(p(248),8,std::bit_cast<int>(result));
    SetPlayerParameter(p(265),8,std::bit_cast<int>(result));
    SetPlayerParameter(p(282),8,std::bit_cast<int>(result));
    SetPlayerParameter(p(224),8,std::bit_cast<int>(result));
    result=g.U(p(52));
    result+=g.U(p(52)+0x4);
    SetPlayerParameter(p(53),5,std::bit_cast<int>(result));
    SetPlayerParameter(p(165),5,std::bit_cast<int>(result));
    SetPlayerParameter(p(147),5,std::bit_cast<int>(result));
    SetPlayerParameter(p(110),5,std::bit_cast<int>(result));
    SetPlayerParameter(p(224),5,std::bit_cast<int>(result));
    SetPlayerParameter(p(282),5,std::bit_cast<int>(result));
    SetPlayerParameter(p(265),5,std::bit_cast<int>(result));
    SetPlayerParameter(p(248),5,std::bit_cast<int>(result));
    result=PlayerStep(p(53),0);
    result=g.Latch(p(54));
    g.W(p(56)+0xc,result);
    result=g.Latch(p(55));
    g.W(p(56)+0x8,result);
    result=g.Any(p(56));
    g.W(p(283)+0xc,result);
    result=g.U(p(57));
    result-=g.U(p(57)+0x4);
    g.W(p(65),result);
    result=g.Room(p(58));
    g.W(p(67),result);
    result=g.Room(p(59));
    g.W(p(66)+0x4,result);
    result=g.U(p(60));
    other=g.U(p(60)+0x4);
    result=std::bit_cast<unsigned>(std::min(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(61)+0x8,result);
    result=g.Room(p(61));
    g.W(p(62)+0x8,result);
    result=g.Sum(p(62));
    g.W(p(63)+0x4,result);
    result=Mux(p(63));
    g.W(p(64),result);
    result=g.U(p(64));
    result+=g.U(p(64)+0x4);
    g.W(p(99)+0x4,result);
    result=g.U(p(65));
    result*=g.U(p(65)+0x4);
    g.W(p(66),result);
    result=Divide(p(66));
    g.W(p(68),result);
    result=g.U(p(67));
    result*=g.U(p(67)+0x4);
    g.W(p(96),result);
    result=g.U(p(68));
    other=g.U(p(68)+0x4);
    result=std::bit_cast<unsigned>(std::max(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(99)+0x8,result);
    result=g.Room(p(69));
    g.W(p(75),result);
    result=g.U(p(70));
    other=g.U(p(70)+0x4);
    result=std::bit_cast<unsigned>(std::min(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(71)+0x8,result);
    result=g.Room(p(71));
    g.W(p(72)+0x8,result);
    result=g.Sum(p(72));
    g.W(p(73)+0x4,result);
    result=Mux(p(73));
    g.W(p(74),result);
    result=g.U(p(74));
    result+=g.U(p(74)+0x4);
    g.W(p(136)+0x4,result);
    result=g.U(p(75));
    result*=g.U(p(75)+0x4);
    g.W(p(133),result);
    result=g.Room(p(76));
    g.W(p(82),result);
    result=g.U(p(77));
    other=g.U(p(77)+0x4);
    result=std::bit_cast<unsigned>(std::min(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(78)+0x8,result);
    result=g.Room(p(78));
    g.W(p(79)+0x8,result);
    result=g.Sum(p(79));
    g.W(p(80)+0x4,result);
    result=Mux(p(80));
    g.W(p(81),result);
    result=g.U(p(81));
    result+=g.U(p(81)+0x4);
    g.W(p(154)+0x4,result);
    result=g.U(p(82));
    result*=g.U(p(82)+0x4);
    g.W(p(113),result);
    result=g.U(p(83));
    result-=g.U(p(83)+0x4);
    g.W(p(91)+0x4,result);
    result=g.Room(p(84));
    g.W(p(90),result);
    result=g.U(p(85));
    other=g.U(p(85)+0x4);
    result=std::bit_cast<unsigned>(std::min(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(86)+0x8,result);
    result=g.Room(p(86));
    g.W(p(87)+0x8,result);
    result=g.Sum(p(87));
    g.W(p(88)+0x4,result);
    result=Mux(p(88));
    g.W(p(89),result);
    result=g.U(p(89));
    result+=g.U(p(89)+0x4);
    g.W(p(122)+0x4,result);
    result=g.U(p(90));
    result*=g.U(p(90)+0x4);
    g.W(p(91),result);
    result=Divide(p(91));
    g.W(p(92)+0x4,result);
    result=g.U(p(92));
    result-=g.U(p(92)+0x4);
    g.W(p(93),result);
    result=g.U(p(93));
    other=g.U(p(93)+0x4);
    result=std::bit_cast<unsigned>(std::max(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(122)+0xc,result);
    result=g.Sum(p(94));
    g.W(p(95),result);
    result=g.U(p(95));
    result-=g.U(p(95)+0x4);
    g.W(p(96)+0x4,result);
    result=Divide(p(96));
    g.W(p(97)+0x4,result);
    result=g.U(p(97));
    result-=g.U(p(97)+0x4);
    g.W(p(98),result);
    result=g.U(p(98));
    other=g.U(p(98)+0x4);
    result=std::bit_cast<unsigned>(std::max(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(99)+0xc,result);
    result=Mux(p(99));
    g.W(p(100)+0xc,result);
    result=g.Curve(p(100));
    g.W(p(101)+0x4,result);
    result=g.Triple(p(101));
    g.W(p(102)+0x4,result);
    result=g.Triple(p(102));
    g.W(p(103)+0x4,result);
    result=g.Triple(p(103));
    g.W(p(104)+0xc,result);
    g.W(p(108)+0x4,result);
    result=g.Curve(p(104));
    g.W(p(105),result);
    result=g.U(p(105));
    result+=g.U(p(105)+0x4);
    g.W(p(106)+0x4,result);
    result=Mux(p(106));
    g.W(p(107)+0x18,result);
    result=g.Ramp(p(107));
    g.W(p(108)+0x8,result);
    g.W(p(109)+0xc,result);
    result=g.Triple(p(108));
    SetPlayerParameter(p(110),2,std::bit_cast<int>(result));
    result=g.Curve(p(109));
    g.W(p(110)+0x18,result);
    result=PlayerStep(p(110),1);
    result=g.Sum(p(111));
    g.W(p(112),result);
    result=g.U(p(112));
    result-=g.U(p(112)+0x4);
    g.W(p(113)+0x4,result);
    result=Divide(p(113));
    g.W(p(114)+0x4,result);
    result=g.U(p(114));
    result-=g.U(p(114)+0x4);
    g.W(p(115),result);
    result=g.U(p(115));
    other=g.U(p(115)+0x4);
    result=std::bit_cast<unsigned>(std::max(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(154)+0xc,result);
    result=g.Sum(p(116));
    g.W(p(117)+0x4,result);
    g.W(p(118)+0x8,result);
    result=g.U(p(117));
    result-=g.U(p(117)+0x4);
    g.W(p(119),result);
    result=g.Room(p(118));
    g.W(p(120)+0x4,result);
    result=g.U(p(119));
    result*=g.U(p(119)+0x4);
    g.W(p(120),result);
    result=Divide(p(120));
    g.W(p(121),result);
    result=g.U(p(121));
    other=g.U(p(121)+0x4);
    result=std::bit_cast<unsigned>(std::max(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(122)+0x8,result);
    result=Mux(p(122));
    g.W(p(123)+0xc,result);
    result=g.Curve(p(123));
    g.W(p(124)+0x4,result);
    result=g.Triple(p(124));
    result=g.Sum(p(125));
    g.W(p(126)+0x4,result);
    g.W(p(127)+0x8,result);
    result=g.U(p(126));
    result-=g.U(p(126)+0x4);
    g.W(p(128),result);
    result=g.Room(p(127));
    g.W(p(129)+0x4,result);
    result=g.U(p(128));
    result*=g.U(p(128)+0x4);
    g.W(p(129),result);
    result=Divide(p(129));
    g.W(p(130),result);
    result=g.U(p(130));
    other=g.U(p(130)+0x4);
    result=std::bit_cast<unsigned>(std::max(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(136)+0x8,result);
    result=g.Sum(p(131));
    g.W(p(132),result);
    result=g.U(p(132));
    result-=g.U(p(132)+0x4);
    g.W(p(133)+0x4,result);
    result=Divide(p(133));
    g.W(p(134)+0x4,result);
    result=g.U(p(134));
    result-=g.U(p(134)+0x4);
    g.W(p(135),result);
    result=g.U(p(135));
    other=g.U(p(135)+0x4);
    result=std::bit_cast<unsigned>(std::max(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(136)+0xc,result);
    result=Mux(p(136));
    g.W(p(137)+0xc,result);
    result=g.Curve(p(137));
    g.W(p(138)+0x4,result);
    result=g.Triple(p(138));
    g.W(p(139)+0x4,result);
    result=g.Triple(p(139));
    g.W(p(140)+0x4,result);
    result=g.Triple(p(140));
    g.W(p(141)+0xc,result);
    g.W(p(145)+0x4,result);
    result=g.Curve(p(141));
    g.W(p(142),result);
    result=g.U(p(142));
    result+=g.U(p(142)+0x4);
    g.W(p(143)+0x4,result);
    result=Mux(p(143));
    g.W(p(144)+0x18,result);
    result=g.Ramp(p(144));
    g.W(p(145)+0x8,result);
    g.W(p(146)+0xc,result);
    result=g.Triple(p(145));
    SetPlayerParameter(p(147),2,std::bit_cast<int>(result));
    result=g.Curve(p(146));
    g.W(p(147)+0x18,result);
    result=PlayerStep(p(147),2);
    result=g.Sum(p(148));
    g.W(p(149)+0x4,result);
    g.W(p(150)+0x8,result);
    result=g.U(p(149));
    result-=g.U(p(149)+0x4);
    g.W(p(151),result);
    result=g.Room(p(150));
    g.W(p(152)+0x4,result);
    result=g.U(p(151));
    result*=g.U(p(151)+0x4);
    g.W(p(152),result);
    result=Divide(p(152));
    g.W(p(153),result);
    result=g.U(p(153));
    other=g.U(p(153)+0x4);
    result=std::bit_cast<unsigned>(std::max(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(154)+0x8,result);
    result=Mux(p(154));
    g.W(p(155)+0xc,result);
    result=g.Curve(p(155));
    g.W(p(156)+0x4,result);
    result=g.Triple(p(156));
    g.W(p(157)+0x4,result);
    result=g.Triple(p(157));
    g.W(p(158)+0x4,result);
    result=g.Triple(p(158));
    g.W(p(159)+0xc,result);
    g.W(p(164)+0x4,result);
    result=g.Curve(p(159));
    g.W(p(160),result);
    result=g.U(p(160));
    result+=g.U(p(160)+0x4);
    g.W(p(161)+0x4,result);
    result=Mux(p(161));
    g.W(p(162)+0x18,result);
    result=g.Ramp(p(162));
    g.W(p(164)+0x8,result);
    g.W(p(163)+0xc,result);
    result=g.Curve(p(163));
    g.W(p(165)+0x18,result);
    result=g.Triple(p(164));
    SetPlayerParameter(p(165),2,std::bit_cast<int>(result));
    result=PlayerStep(p(165),3);
    result=g.U(p(166));
    result-=g.U(p(166)+0x4);
    g.W(p(174),result);
    result=g.Room(p(167));
    g.W(p(176),result);
    result=g.Room(p(168));
    g.W(p(175)+0x4,result);
    result=g.U(p(169));
    other=g.U(p(169)+0x4);
    result=std::bit_cast<unsigned>(std::min(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(170)+0x8,result);
    result=g.Room(p(170));
    g.W(p(171)+0x8,result);
    result=g.Sum(p(171));
    g.W(p(172)+0x4,result);
    result=Mux(p(172));
    g.W(p(173),result);
    result=g.U(p(173));
    result+=g.U(p(173)+0x4);
    g.W(p(213)+0x4,result);
    result=g.U(p(174));
    result*=g.U(p(174)+0x4);
    g.W(p(175),result);
    result=Divide(p(175));
    g.W(p(177),result);
    result=g.U(p(176));
    result*=g.U(p(176)+0x4);
    g.W(p(210),result);
    result=g.U(p(177));
    other=g.U(p(177)+0x4);
    result=std::bit_cast<unsigned>(std::max(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(213)+0x8,result);
    result=g.Room(p(178));
    g.W(p(184),result);
    result=g.U(p(179));
    other=g.U(p(179)+0x4);
    result=std::bit_cast<unsigned>(std::min(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(180)+0x8,result);
    result=g.Room(p(180));
    g.W(p(181)+0x8,result);
    result=g.Sum(p(181));
    g.W(p(182)+0x4,result);
    result=Mux(p(182));
    g.W(p(183),result);
    result=g.U(p(183));
    result+=g.U(p(183)+0x4);
    g.W(p(271)+0x4,result);
    result=g.U(p(184));
    result*=g.U(p(184)+0x4);
    g.W(p(268),result);
    result=g.U(p(185));
    result-=g.U(p(185)+0x4);
    g.W(p(193),result);
    result=g.Room(p(186));
    g.W(p(195),result);
    result=g.Room(p(187));
    g.W(p(194)+0x4,result);
    result=g.U(p(188));
    other=g.U(p(188)+0x4);
    result=std::bit_cast<unsigned>(std::min(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(189)+0x8,result);
    result=g.Room(p(189));
    g.W(p(190)+0x8,result);
    result=g.Sum(p(190));
    g.W(p(191)+0x4,result);
    result=Mux(p(191));
    g.W(p(192),result);
    result=g.U(p(192));
    result+=g.U(p(192)+0x4);
    g.W(p(254)+0x4,result);
    result=g.U(p(193));
    result*=g.U(p(193)+0x4);
    g.W(p(194),result);
    result=Divide(p(194));
    g.W(p(196),result);
    result=g.U(p(195));
    result*=g.U(p(195)+0x4);
    g.W(p(251),result);
    result=g.U(p(196));
    other=g.U(p(196)+0x4);
    result=std::bit_cast<unsigned>(std::max(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(254)+0x8,result);
    result=g.U(p(197));
    result-=g.U(p(197)+0x4);
    g.W(p(205)+0x4,result);
    result=g.Room(p(198));
    g.W(p(204),result);
    result=g.U(p(199));
    other=g.U(p(199)+0x4);
    result=std::bit_cast<unsigned>(std::min(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(200)+0x8,result);
    result=g.Room(p(200));
    g.W(p(201)+0x8,result);
    result=g.Sum(p(201));
    g.W(p(202)+0x4,result);
    result=Mux(p(202));
    g.W(p(203),result);
    result=g.U(p(203));
    result+=g.U(p(203)+0x4);
    g.W(p(237)+0x4,result);
    result=g.U(p(204));
    result*=g.U(p(204)+0x4);
    g.W(p(205),result);
    result=Divide(p(205));
    g.W(p(206)+0x4,result);
    result=g.U(p(206));
    result-=g.U(p(206)+0x4);
    g.W(p(207),result);
    result=g.U(p(207));
    other=g.U(p(207)+0x4);
    result=std::bit_cast<unsigned>(std::max(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(237)+0xc,result);
    result=g.Sum(p(208));
    g.W(p(209),result);
    result=g.U(p(209));
    result-=g.U(p(209)+0x4);
    g.W(p(210)+0x4,result);
    result=Divide(p(210));
    g.W(p(211)+0x4,result);
    result=g.U(p(211));
    result-=g.U(p(211)+0x4);
    g.W(p(212),result);
    result=g.U(p(212));
    other=g.U(p(212)+0x4);
    result=std::bit_cast<unsigned>(std::max(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(213)+0xc,result);
    result=Mux(p(213));
    g.W(p(214)+0xc,result);
    result=g.Curve(p(214));
    g.W(p(215)+0x4,result);
    result=g.Triple(p(215));
    g.W(p(216)+0x4,result);
    result=g.Triple(p(216));
    g.W(p(217)+0x4,result);
    result=g.Triple(p(217));
    g.W(p(218)+0xc,result);
    g.W(p(222)+0x4,result);
    result=g.Curve(p(218));
    g.W(p(219),result);
    result=g.U(p(219));
    result+=g.U(p(219)+0x4);
    g.W(p(220)+0x4,result);
    result=Mux(p(220));
    g.W(p(221)+0x18,result);
    result=g.Ramp(p(221));
    g.W(p(222)+0x8,result);
    g.W(p(223)+0xc,result);
    result=g.Triple(p(222));
    SetPlayerParameter(p(224),2,std::bit_cast<int>(result));
    result=g.Curve(p(223));
    g.W(p(224)+0x18,result);
    result=PlayerStep(p(224),4);
    result=g.Sum(p(225));
    g.W(p(227)+0x4,result);
    g.W(p(226)+0x8,result);
    result=g.Room(p(226));
    g.W(p(229)+0x4,result);
    result=g.U(p(227));
    result-=g.U(p(227)+0x4);
    g.W(p(228),result);
    result=g.U(p(228));
    result*=g.U(p(228)+0x4);
    g.W(p(229),result);
    result=Divide(p(229));
    g.W(p(230),result);
    result=g.U(p(230));
    other=g.U(p(230)+0x4);
    result=std::bit_cast<unsigned>(std::max(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(271)+0x8,result);
    result=g.Sum(p(231));
    g.W(p(232)+0x4,result);
    g.W(p(233)+0x8,result);
    result=g.U(p(232));
    result-=g.U(p(232)+0x4);
    g.W(p(234),result);
    result=g.Room(p(233));
    g.W(p(235)+0x4,result);
    result=g.U(p(234));
    result*=g.U(p(234)+0x4);
    g.W(p(235),result);
    result=Divide(p(235));
    g.W(p(236),result);
    result=g.U(p(236));
    other=g.U(p(236)+0x4);
    result=std::bit_cast<unsigned>(std::max(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(237)+0x8,result);
    result=Mux(p(237));
    g.W(p(238)+0xc,result);
    result=g.Curve(p(238));
    g.W(p(239)+0x4,result);
    result=g.Triple(p(239));
    g.W(p(240)+0x4,result);
    result=g.Triple(p(240));
    g.W(p(241)+0x4,result);
    result=g.Triple(p(241));
    g.W(p(242)+0xc,result);
    g.W(p(247)+0x4,result);
    result=g.Curve(p(242));
    g.W(p(243),result);
    result=g.U(p(243));
    result+=g.U(p(243)+0x4);
    g.W(p(244)+0x4,result);
    result=Mux(p(244));
    g.W(p(245)+0x18,result);
    result=g.Ramp(p(245));
    g.W(p(247)+0x8,result);
    g.W(p(246)+0xc,result);
    result=g.Curve(p(246));
    g.W(p(248)+0x18,result);
    result=g.Triple(p(247));
    SetPlayerParameter(p(248),2,std::bit_cast<int>(result));
    result=PlayerStep(p(248),5);
    result=g.Sum(p(249));
    g.W(p(250),result);
    result=g.U(p(250));
    result-=g.U(p(250)+0x4);
    g.W(p(251)+0x4,result);
    result=Divide(p(251));
    g.W(p(252)+0x4,result);
    result=g.U(p(252));
    result-=g.U(p(252)+0x4);
    g.W(p(253),result);
    result=g.U(p(253));
    other=g.U(p(253)+0x4);
    result=std::bit_cast<unsigned>(std::max(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(254)+0xc,result);
    result=Mux(p(254));
    g.W(p(255)+0xc,result);
    result=g.Curve(p(255));
    g.W(p(256)+0x4,result);
    result=g.Triple(p(256));
    g.W(p(257)+0x4,result);
    result=g.Triple(p(257));
    g.W(p(258)+0x4,result);
    result=g.Triple(p(258));
    g.W(p(259)+0xc,result);
    g.W(p(263)+0x4,result);
    result=g.Curve(p(259));
    g.W(p(260),result);
    result=g.U(p(260));
    result+=g.U(p(260)+0x4);
    g.W(p(261)+0x4,result);
    result=Mux(p(261));
    g.W(p(262)+0x18,result);
    result=g.Ramp(p(262));
    g.W(p(263)+0x8,result);
    g.W(p(264)+0xc,result);
    result=g.Triple(p(263));
    SetPlayerParameter(p(265),2,std::bit_cast<int>(result));
    result=g.Curve(p(264));
    g.W(p(265)+0x18,result);
    result=PlayerStep(p(265),6);
    result=g.Sum(p(266));
    g.W(p(267),result);
    result=g.U(p(267));
    result-=g.U(p(267)+0x4);
    g.W(p(268)+0x4,result);
    result=Divide(p(268));
    g.W(p(269)+0x4,result);
    result=g.U(p(269));
    result-=g.U(p(269)+0x4);
    g.W(p(270),result);
    result=g.U(p(270));
    other=g.U(p(270)+0x4);
    result=std::bit_cast<unsigned>(std::max(std::bit_cast<int>(result),std::bit_cast<int>(other)));
    g.W(p(271)+0xc,result);
    result=Mux(p(271));
    g.W(p(272)+0xc,result);
    result=g.Curve(p(272));
    g.W(p(273)+0x4,result);
    result=g.Triple(p(273));
    g.W(p(274)+0x4,result);
    result=g.Triple(p(274));
    g.W(p(275)+0x4,result);
    result=g.Triple(p(275));
    g.W(p(276)+0xc,result);
    g.W(p(280)+0x4,result);
    result=g.Curve(p(276));
    g.W(p(277),result);
    result=g.U(p(277));
    result+=g.U(p(277)+0x4);
    g.W(p(278)+0x4,result);
    result=Mux(p(278));
    g.W(p(279)+0x18,result);
    result=g.Ramp(p(279));
    g.W(p(280)+0x8,result);
    g.W(p(281)+0xc,result);
    result=g.Triple(p(280));
    SetPlayerParameter(p(282),2,std::bit_cast<int>(result));
    result=g.Curve(p(281));
    g.W(p(282)+0x18,result);
    result=PlayerStep(p(282),7);
    result=0;
}
bool NativeEngineGraph::Load(const std::filesystem::path& path,std::string& error) {
    std::ifstream input(path,std::ios::binary);
    std::vector<unsigned char> image{std::istreambuf_iterator<char>(input),{}};
    try {
        if(image.size()<0x5c||std::memcmp(image.data(),"ABKC",4))throw std::runtime_error("invalid CAR module");
        const unsigned section=Word(image,0x1c),source=Word(image,section+0x2c),bytes=Word(image,section+0x30);
        if(source>image.size()||bytes>image.size()-source||bytes<24||section+0x28>image.size()||image[section+0x24]!=8)
            throw std::runtime_error("unsupported CAR graph section");
        core_.image_=std::move(image);
        core_.data_.assign(core_.image_.begin()+source+24,core_.image_.begin()+source+bytes);
        nodes_.clear();samples_.clear();players_={};playerNodes_={};
        unsigned at=0,player=0;
        for(const auto kind:kEngineNodes) {
            nodes_.push_back(at);
            unsigned size=0;
            switch(kind) {
            case EngineNodeKind::Trigger:size=20;break;
            case EngineNodeKind::Inputs:
                if(core_.U(at+16)!=26)throw std::runtime_error("unsupported CAR input count");
                size=20+26*4;break;
            case EngineNodeKind::Room:case EngineNodeKind::Triple:size=12;break;
            case EngineNodeKind::Latch:size=24;break;
            case EngineNodeKind::Ramp:size=28;break;
            case EngineNodeKind::Curve:case EngineNodeKind::Oscillator:
            case EngineNodeKind::Pick:case EngineNodeKind::Destroy:size=16;break;
            case EngineNodeKind::Mux:case EngineNodeKind::Sum:case EngineNodeKind::Product:size=8+core_.B(at)*4;break;
            case EngineNodeKind::Any:size=4+core_.B(at)*4;break;
            case EngineNodeKind::Player: {
                if(player>=players_.size())throw std::runtime_error("too many CAR players");
                playerNodes_[player++]=at;
                size=28+core_.B(at+14)*12+core_.B(at+15)*8;
                const unsigned table=core_.U(at+4),count=Word(core_.image_,table);
                if(!count||count>(core_.image_.size()-std::min<std::size_t>(table+4,core_.image_.size()))/12)
                    throw std::runtime_error("invalid CAR sample selector");
                for(unsigned i=0;i<count;++i) {
                    const unsigned entry=table+4+i*12;
                    if(Word(core_.image_,entry)!=0xff00||Word(core_.image_,entry+8)!=0)
                        throw std::runtime_error("unsupported CAR sample entry");
                    const auto sample=Word(core_.image_,entry+4);
                    if(std::find(samples_.begin(),samples_.end(),sample)==samples_.end())samples_.push_back(sample);
                }
                break;
            }
            default:size=8;break;
            }
            if(at>core_.data_.size()||size>core_.data_.size()-at)throw std::runtime_error("truncated CAR node");
            at+=size;
        }
        if(at!=core_.data_.size()||player!=8)throw std::runtime_error("unsupported CAR template layout");
        error.clear();return true;
    } catch(const std::exception& e){error=e.what();nodes_.clear();return false;}
}
void NativeEngineGraph::SetPlayerParameter(unsigned at,unsigned kind,int value) {
    for(unsigned i=0;i<core_.B(at+14);++i) {
        const auto field=at+28+i*12;
        if(core_.B(field)==kind){core_.W(field+8,std::bit_cast<unsigned>(value));return;}
    }
}
unsigned NativeEngineGraph::Mux(unsigned at) {
    const int index=core_.I(at+4);
    return index<=0||index>int(core_.B(at))?0:core_.U(at+4+unsigned(index)*4);
}
unsigned NativeEngineGraph::Divide(unsigned at) {
    const int divisor=core_.I(at+4);
    return divisor?std::bit_cast<unsigned>(core_.I(at)/divisor):0;
}
unsigned NativeEngineGraph::Oscillator(unsigned at) {
    return math::WithPrecision([&]<class Real>() -> unsigned {
        auto& g=core_;const int period=g.I(at+8);if(period<=0)return 0;
        const float step=float(Real(g.elapsed_)/period);const int swing=g.I(at+12);
        if(g.F(at+4)>=1) {Real phase=g.F(at+4);do{phase-=1;}while(phase>=1);g.V(at+4,float(phase));}
        const Real phase=g.F(at+4);float shaped=0;
        switch(g.B(at)) {
        case 0:shaped=float(Real(EngineWaveAt(int(std::nearbyint(float(phase*1024)))))*float(swing)*Real(1.f/65536));break;
        case 1:shaped=phase>=Real(.5f)?float(swing):0;break;
        case 2:shaped=float(Real(swing)*phase);break;
        default:shaped=float(phase<Real(.5f)?Real(swing)*phase*2:(Real(1)-phase)*swing*2);break;
        }
        g.V(at+4,float(Real(step)+g.F(at+4)));
        return std::bit_cast<unsigned>(int(std::nearbyint(shaped)));
    });
}
unsigned NativeEngineGraph::PlayerStep(unsigned at,unsigned index) {
    auto& g=core_;auto& output=players_[index];
    const int wanted=std::clamp(g.I(at+24),0,2),current=std::int8_t(g.B(at+12)),kind=std::int8_t(g.B(at+16));
    output.restart=false;
    if(wanted!=current) {
        if(wanted==0)g.Byte(at+16,0xff);
        else if(wanted==1&&kind<0&&!(current==2&&g.B(at+13)==1)){output.restart=true;g.Byte(at+16,0);}
        g.Byte(at+13,unsigned(current));g.Byte(at+12,unsigned(wanted));
    }
    output.active=wanted==1&&std::int8_t(g.B(at+16))>=0;
    const auto table=g.U(at+4),count=Word(g.image_,table);
    const auto selection=unsigned(std::clamp(g.I(at+20),0,int(count)-1));
    output.selector=Word(g.image_,table+8+selection*12);
    output.parameters={};output.parameters[0]=4096;output.parameters[2]=32767;
    output.parameters[6]=65535;output.parameters[8]=32767;
    for(unsigned n=0;n<g.B(at+14);++n) {
        const auto field=at+28+n*12,type=g.B(field);
        if(type<output.parameters.size())output.parameters[type]=g.I(field+8);
        if(output.active)g.W(field+4,g.U(field+8));
    }
    return output.active?1:unsigned(wanted);
}
void NativeEngineGraph::PlayerFinished(unsigned index) {
    if(index>=players_.size()||!players_[index].active)return;
    core_.Byte(playerNodes_[index]+16,0xff);players_[index].active=false;
}
std::span<const NativeEngineGraph::Player> NativeEngineGraph::Update(std::span<const int,26> input,
        float milliseconds,const NativeSirenGraph::Random& random) {
    if(nodes_.empty()||!std::isfinite(milliseconds)||milliseconds<=0||!random)
        throw std::runtime_error("invalid CAR graph update");
    const auto previous=platform::NativeFpMode::Capture();platform::NativeFpMode::ApplyDeviceMode();
    try {
        core_.elapsed_=milliseconds;core_.random_=&random;
        for(unsigned i=0;i<26;++i)core_.W(p(1)+20+i*4,std::bit_cast<unsigned>(input[i]));
        Step();
    }catch(...){previous.Apply();throw;}
    previous.Apply();return players_;
}
}
