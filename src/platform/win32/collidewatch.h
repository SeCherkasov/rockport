#pragma once

// A record of every world contact the collider accepted, written to the log
// as it happens.
//
// It exists for a defect that cannot be asked to happen: the car strikes
// something that is not drawn, rarely, in no fixed place, and not on demand.
// Halving the replacements asks a question no single run can answer -- three
// clean passes through the same spot mean only that the thing did not come
// that time, and a bisect fed on that answer walks confidently into the wrong
// half. What can be had instead is evidence: the contact the collider took is
// a fact, and if it is in the log then the run that finally catches the defect
// leaves behind the point, the normal, the depth and the whole contact record
// rather than an impression.
//
// Nothing is written unless nfsmw_decomp.cfg asks with `collide`, so the cost
// to an ordinary run is one predictable branch per contact.

namespace nfs {

// Reads the config and says in the log whether the watch is armed.
void StartCollideWatch();

// Cheap enough to sit in the collider's inner loop: one load of a bool.
bool CollideWatchOn();

// One accepted contact. `point` and `normal` are three floats each, `record`
// is the 0x58-byte block the probe filled, `responder` is the object whose
// first vtable slot was asked, and `accepted` is what it answered.
void ReportContact(const float* point, const float* normal, float depth,
                   const void* record, const void* responder,
                   unsigned char accepted);

// The other way a car is stopped by the world: the sweep against a world box
// rather than a contact taken from an instance's own geometry. The two paths
// share nothing -- 0x0077AA30 is reached from RigidBody::DoInstanceCollision3d
// alone -- so a run that logs one of them says nothing about the other, and a
// silent log was read as a quiet drive once already.
void ReportBoxHit(const void* body, const void* box, const float* point,
                  const float* halfExtents, float distance);

// Which of the collision bodies control actually entered. A silent log says
// nothing about why it is silent: the contact may not have happened, the floor
// may have refused it, or control may never have reached the body at all. Only
// a count taken at the door tells those apart, and on 20 сентября 2026 a run
// with zero lines was read as the first when it was the third.
//
// Counted before every refusal the body makes, so the number is entries and
// not accepted contacts.
enum CollidePath {
    kPathInstance = 0,    // 0x0077AA30 WCollisionMgr::Collide
    kPathWorldBox = 1,    // 0x00698EA0 RigidBody::ResolveWorldOBBCollision
    kPathObb = 2,         // 0x006A7290 RigidBody::DoObbCollision
    kPathSuspension = 3,  // 0x0069E530 SuspensionRacer::OnCollision
    kPathCount = 4
};

void NoteCollidePath(CollidePath path);

// The contact record a car's own suspension is handed. Unlike the two above it
// carries what was struck -- the object at +0x4C -- which is the one thing the
// defect is about, and it is reached through a vtable slot rather than a direct
// call, which is why the two paths above stayed silent through a run that had
// a collision in it.
void ReportImpact(const void* self, const void* record);

// Every ECollision event, taken where all four builders meet: 0x006211D0,
// which is ours. Who built it is not guessed from the arguments but read off
// the stack -- `caller` is the return address, so the answer covers the one
// builder we never replaced (0x00698650) exactly as well as our own two.
//
// Named at the common point because naming them one by one failed twice: the
// point of a payload is not where every builder puts it, and a builder whose
// messages never matched read as innocent when it was merely invisible.
//
// `payload` is the 0x80-byte block that becomes the record the suspension is
// later handed.
void ReportBuild(const void* caller, const void* payload);

// Every rigid body the physics step walks, whether it touches anything or not.
// RigidBody::DoObbCollision is ours and runs over every body each frame --
// roughly a million calls a drive -- so a census taken here needs no collision
// at all: the car that is not drawn is simply one of the bodies standing here,
// and what it lacks compared with its neighbours is the answer.
//
// Cars are kept and the rest ignored: a body is an RBVehicle when its first
// word is the table 0x008AC938, which RBVehicle::RBVehicle alone writes.
void NoteBody(const void* body);

// Cars built and cars deleted, counted at RBVehicle::RBVehicle (0x006B7AD0)
// and at its deleting destructor (0x006B9590). The ghost is a car that ought
// not to exist, so the defect has a number -- the population the physics
// carries -- and a population that only grows is a leak whatever the eye
// says. This matters for the bisect: "два тела 008AC938" counts every
// collision with an ordinary car too, so it cannot tell a ghost from a
// kerbside fender-bender, and a division run on eyes alone answers a
// different question every drive.
void NoteCarBorn();
void NoteCarGone();

// The question the renderer itself puts to every car it walks:
// DrawCar::IsRenderable (0x006BBBB0), reached only through the vtable slots
// 0x008AD910 (traffic) and 0x008ADCD0 (racers). Counting the askings and the
// last answer separates three cases a still picture cannot: the renderer
// never asked about this car, it asked and was refused, or it was allowed and
// the car is still not on the screen. `self` is the same pointer the census
// already prints under IRenderable, so the two line up without a search.
// `caller` is the return address, so the answer names the renderer's own
// walk rather than being guessed from the vtable: the same trick that named
// the builder of the collision event.
void NoteRenderable(const void* self, unsigned answer, const void* caller);

}  // namespace nfs
