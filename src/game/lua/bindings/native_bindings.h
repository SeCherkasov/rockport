#pragma once

namespace nfs::lua { struct ValueStack; }

namespace nfs::lua::bindings {

using NativeFunction = int(void* state);

int PushSimulationObjectResult(ValueStack* state, void* object);
int PushRuntimeInstanceResult(ValueStack* state, void* object);

int CallNumberProcedure(void* state);
int CallProcedure(void* state);
int CallBooleanTextProcedure(void* state);
int CallTwoTextsProcedure(void* state);
int CallBooleanProcedure(void* state);
int CallIntegerProcedure(void* state);
int CallTwoIntegersProcedure(void* state);
int CallTextProcedure(void* state);
int CallTextNumberProcedure(void* state);
int CallTextBooleanProcedure(void* state);

int CallObjectTwoTextsIntegerTwoTextsProcedure(void* state);
int CallObjectTextTwoBooleansProcedure(void* state);
int CallObjectSimulationObjectIntegerProcedure(void* state);
int CallObjectTwoNumbersProcedure(void* state);
int CallObjectTextProcedure(void* state);
int CallObjectProcedure(void* state);
int CallIntegerObjectProcedure(void* state);
int CallTwoObjectsSimulationObjectNumberProcedure(void* state);
int CallTwoObjectsNumberBooleanProcedure(void* state);
int CallThreeObjectsNumberProcedure(void* state);
int CallSimulationObjectIntegerProcedure(void* state);
int CallSimulationObjectProcedure(void* state);
int CallSimulationObjectNumberProcedure(void* state);

int BooleanFromSimulationMember(void* state);
int CallMemberWithTwoObjects(void* state);
int CallMember(void* state);
int CallMemberWithObject(void* state);
int CallMemberWithNumber(void* state);
int CallMemberWithBoolean(void* state);

int BooleanFromSimulationObject(void* state);
int BooleanFromProcedure(void* state);
int SimulationObjectFromInteger(void* state);
int BooleanFromObject(void* state);
int IntegerFromInteger(void* state);
int BooleanFromInteger(void* state);
int IntegerFromSimulationObjectAndInteger(void* state);
int IntegerFromSimulationObject(void* state);
int IntegerFromProcedure(void* state);
int RuntimeInstanceFromInteger(void* state);
int NumberFromSimulationObjectAndObject(void* state);
int NumberFromSimulationObject(void* state);
int NumberFromProcedure(void* state);

}  // namespace nfs::lua::bindings
