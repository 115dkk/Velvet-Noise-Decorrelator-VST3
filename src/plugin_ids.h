#pragma once

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/vst/vsttypes.h"

namespace dynamic_velvet
{
static const Steinberg::FUID ProcessorUID(
	0x5f3c0e4a, 0x72514a19, 0xb9a5ed8e, 0x16d2b401);
static const Steinberg::FUID ControllerUID(
	0xe189a457, 0x03af463e, 0x9af62ef2, 0xc74a661d);

enum ParameterId : Steinberg::Vst::ParamID
{
	kDynamicId = 100,
	kAmountId,
	kLengthId,
	kDensityId,
	kRefreshId,
	kTransitionId,
	kDecayId,
	kVariationId,
	kBypassId
};
}
