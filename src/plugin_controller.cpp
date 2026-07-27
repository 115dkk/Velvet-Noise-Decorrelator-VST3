#include "plugin_controller.h"

#include "base/source/fstreamer.h"
#include "public.sdk/source/vst/vstparameters.h"

#include "plugin_ids.h"

namespace dynamic_velvet
{
using namespace Steinberg;
using namespace Steinberg::Vst;

FUnknown* Controller::createInstance(void*)
{
	return static_cast<IEditController*>(new Controller());
}

tresult PLUGIN_API Controller::initialize(FUnknown* context)
{
	const tresult result = EditController::initialize(context);
	if (result != kResultOk)
		return result;

	auto* mode = new StringListParameter(STR16("Mode"), kDynamicId);
	mode->appendString(STR16("Static"));
	mode->appendString(STR16("Dynamic"));
	mode->getInfo().defaultNormalizedValue = 1.0;
	mode->setNormalized(1.0);
	parameters.addParameter(mode);
	parameters.addParameter(new RangeParameter(
		STR16("Amount"), kAmountId, STR16("%"), 0.0, 100.0, 100.0));
	parameters.addParameter(new RangeParameter(
		STR16("Time Spread"), kLengthId, STR16("ms"), 1.0, 100.0, 27.5625));
	parameters.addParameter(new RangeParameter(
		STR16("Density"), kDensityId, STR16("imp/s"), 100.0, 4000.0, 1088.435));
	parameters.addParameter(new RangeParameter(
		STR16("Evolution"), kRefreshId, STR16("s"), 0.1, 60.0, 5.0));
	parameters.addParameter(new RangeParameter(
		STR16("Transition"), kTransitionId, STR16("ms"), 1.0, 2000.0, 250.0));
	parameters.addParameter(new RangeParameter(
		STR16("Decay"), kDecayId, STR16("dB"), -120.0, 0.0, -60.0));
	parameters.addParameter(new RangeParameter(
		STR16("Variation"), kVariationId, nullptr,
		1.0, 4294967295.0, 2050083136.0, 0,
		ParameterInfo::kCanAutomate));
	parameters.addParameter(STR16("Bypass"), nullptr, 1, 0.0,
		ParameterInfo::kCanAutomate | ParameterInfo::kIsBypass, kBypassId);
	return kResultOk;
}

tresult PLUGIN_API Controller::setComponentState(IBStream* state)
{
	if (state == nullptr)
		return kInvalidArgument;
	IBStreamer stream(state, kLittleEndian);
	int32 dynamic = 1;
	int32 bypass = 0;
	double amount = 1.0;
	double length = 27.5625;
	double density = 1088.435;
	double refresh = 5.0;
	double transition = 250.0;
	double decay = -60.0;
	uint64 seed = 1;
	if (!stream.readInt32(dynamic)
		|| !stream.readInt32(bypass)
		|| !stream.readDouble(amount)
		|| !stream.readDouble(length)
		|| !stream.readDouble(density)
		|| !stream.readDouble(refresh)
		|| !stream.readDouble(transition)
		|| !stream.readDouble(decay)
		|| !stream.readInt64u(seed))
		return kResultFalse;

	setParamNormalized(kDynamicId, dynamic ? 1.0 : 0.0);
	setParamNormalized(kBypassId, bypass ? 1.0 : 0.0);
	setParamNormalized(kAmountId, amount);
	setParamNormalized(kLengthId, (length - 1.0) / 99.0);
	setParamNormalized(kDensityId, (density - 100.0) / 3900.0);
	setParamNormalized(kRefreshId, (refresh - 0.1) / 59.9);
	setParamNormalized(kTransitionId, (transition - 1.0) / 1999.0);
	setParamNormalized(kDecayId, (decay + 120.0) / 120.0);
	setParamNormalized(kVariationId,
		(static_cast<double>(seed) - 1.0) / 4294967294.0);
	return kResultOk;
}
}
