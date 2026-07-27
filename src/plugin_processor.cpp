#include "plugin_processor.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

#include "base/source/fstreamer.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/vstspeaker.h"

#include "plugin_ids.h"

namespace dynamic_velvet
{
using namespace Steinberg;
using namespace Steinberg::Vst;

namespace
{
constexpr int32 MaximumChannels = 16;

template <typename Sample>
void copyOrClear(Sample* const* output, const Sample* const* input,
	int32 channels, int32 samples) noexcept
{
	for (int32 c = 0; c < channels; ++c)
	{
		if (output[c] == nullptr)
			continue;
		if (input[c] == nullptr)
			std::fill_n(output[c], samples, Sample {});
		else if (output[c] != input[c])
			std::copy_n(input[c], samples, output[c]);
	}
}

template <typename Sample>
uint64 detectSilence(Sample* const* output,
	int32 channels, int32 samples) noexcept
{
	uint64 flags = 0;
	for (int32 c = 0; c < channels; ++c)
	{
		bool silent = output[c] == nullptr;
		if (output[c] != nullptr)
		{
			silent = std::all_of(output[c], output[c] + samples,
				[](Sample value) { return value == Sample {}; });
		}
		if (silent)
			flags |= uint64 { 1 } << c;
	}
	return flags;
}

double fromNormalized(double value, double minimum, double maximum)
{
	return minimum + std::clamp(value, 0.0, 1.0) * (maximum - minimum);
}
}

Processor::Processor()
{
	setControllerClass(ControllerUID);
}

FUnknown* Processor::createInstance(void*)
{
	return static_cast<IAudioProcessor*>(new Processor());
}

tresult PLUGIN_API Processor::initialize(FUnknown* context)
{
	const tresult result = AudioEffect::initialize(context);
	if (result != kResultOk)
		return result;
	addAudioInput(STR16("Input"), SpeakerArr::kStereo);
	addAudioOutput(STR16("Output"), SpeakerArr::kStereo);
	return kResultOk;
}

tresult PLUGIN_API Processor::setBusArrangements(
	SpeakerArrangement* inputs, int32 numInputs,
	SpeakerArrangement* outputs, int32 numOutputs)
{
	if (numInputs != 1 || numOutputs != 1)
		return kResultFalse;
	const int32 inputChannels = SpeakerArr::getChannelCount(inputs[0]);
	const int32 outputChannels = SpeakerArr::getChannelCount(outputs[0]);
	if (inputChannels < 1 || inputChannels != outputChannels
		|| inputChannels > MaximumChannels)
		return kResultFalse;

	const tresult result = AudioEffect::setBusArrangements(
		inputs, numInputs, outputs, numOutputs);
	if (result == kResultOk)
		currentChannels = inputChannels;
	return result;
}

tresult PLUGIN_API Processor::setupProcessing(ProcessSetup& setup)
{
	const tresult result = AudioEffect::setupProcessing(setup);
	if (result != kResultOk)
		return result;
	currentSampleRate = setup.sampleRate;
	return prepareCore() ? kResultOk : kResultFalse;
}

tresult PLUGIN_API Processor::canProcessSampleSize(int32 symbolicSampleSize)
{
	return symbolicSampleSize == kSample32 || symbolicSampleSize == kSample64
		? kResultTrue : kResultFalse;
}

tresult PLUGIN_API Processor::setActive(TBool state)
{
	if (state)
	{
		if (!core.isPrepared() && !prepareCore())
			return kResultFalse;
		core.reset();
	}
	return AudioEffect::setActive(state);
}

tresult PLUGIN_API Processor::process(ProcessData& data)
{
	applyParameterChanges(data.inputParameterChanges);
	if (parametersDirty)
	{
		if (!core.setParameters(parameters))
			return kResultFalse;
		parametersDirty = false;
	}

	// Hosts legitimately call process with no audio buses when flushing
	// automation. Parameter changes above still need to be accepted.
	if (data.numSamples <= 0 || data.numInputs == 0 || data.numOutputs == 0)
		return kResultOk;

	if (data.inputs[0].numChannels != currentChannels
		|| data.outputs[0].numChannels != currentChannels)
		return kResultFalse;

	if (data.symbolicSampleSize == kSample32)
	{
		std::array<const float*, MaximumChannels> input = {};
		std::array<float*, MaximumChannels> output = {};
		for (int32 c = 0; c < currentChannels; ++c)
		{
			input[c] = data.inputs[0].channelBuffers32[c];
			output[c] = data.outputs[0].channelBuffers32[c];
		}
		if (bypassed)
			copyOrClear(output.data(), input.data(), currentChannels, data.numSamples);
		else
			core.process(output.data(), input.data(),
				static_cast<std::size_t>(data.numSamples));
		data.outputs[0].silenceFlags = detectSilence(
			output.data(), currentChannels, data.numSamples);
	}
	else if (data.symbolicSampleSize == kSample64)
	{
		std::array<const double*, MaximumChannels> input = {};
		std::array<double*, MaximumChannels> output = {};
		for (int32 c = 0; c < currentChannels; ++c)
		{
			input[c] = data.inputs[0].channelBuffers64[c];
			output[c] = data.outputs[0].channelBuffers64[c];
		}
		if (bypassed)
			copyOrClear(output.data(), input.data(), currentChannels, data.numSamples);
		else
			core.process(output.data(), input.data(),
				static_cast<std::size_t>(data.numSamples));
		data.outputs[0].silenceFlags = detectSilence(
			output.data(), currentChannels, data.numSamples);
	}
	else
	{
		return kResultFalse;
	}

	return kResultOk;
}

tresult PLUGIN_API Processor::setState(IBStream* state)
{
	if (state == nullptr)
		return kInvalidArgument;
	IBStreamer stream(state, kLittleEndian);
	int32 dynamic = 1;
	int32 bypass = 0;
	uint64 seed = 0;
	if (!stream.readInt32(dynamic)
		|| !stream.readInt32(bypass)
		|| !stream.readDouble(parameters.amount)
		|| !stream.readDouble(parameters.lengthMs)
		|| !stream.readDouble(parameters.density)
		|| !stream.readDouble(parameters.refreshSeconds)
		|| !stream.readDouble(parameters.transitionMs)
		|| !stream.readDouble(parameters.decayDb)
		|| !stream.readInt64u(seed))
		return kResultFalse;
	parameters.dynamic = dynamic != 0;
	bypassed = bypass != 0;
	parameters.seed = seed;
	parametersDirty = true;
	return kResultOk;
}

tresult PLUGIN_API Processor::getState(IBStream* state)
{
	if (state == nullptr)
		return kInvalidArgument;
	IBStreamer stream(state, kLittleEndian);
	if (!stream.writeInt32(parameters.dynamic ? 1 : 0)
		|| !stream.writeInt32(bypassed ? 1 : 0)
		|| !stream.writeDouble(parameters.amount)
		|| !stream.writeDouble(parameters.lengthMs)
		|| !stream.writeDouble(parameters.density)
		|| !stream.writeDouble(parameters.refreshSeconds)
		|| !stream.writeDouble(parameters.transitionMs)
		|| !stream.writeDouble(parameters.decayDb)
		|| !stream.writeInt64u(parameters.seed))
		return kResultFalse;
	return kResultOk;
}

void Processor::applyParameterChanges(IParameterChanges* changes) noexcept
{
	if (changes == nullptr)
		return;
	for (int32 i = 0; i < changes->getParameterCount(); ++i)
	{
		IParamValueQueue* queue = changes->getParameterData(i);
		if (queue == nullptr || queue->getPointCount() == 0)
			continue;
		int32 offset = 0;
		ParamValue value = 0.0;
		if (queue->getPoint(queue->getPointCount() - 1, offset, value) == kResultOk)
			setNormalized(queue->getParameterId(), value);
	}
}

void Processor::setNormalized(ParamID id, ParamValue normalized) noexcept
{
	switch (id)
	{
	case kDynamicId:
		parameters.dynamic = normalized >= 0.5;
		break;
	case kAmountId:
		parameters.amount = std::clamp(normalized, 0.0, 1.0);
		break;
	case kLengthId:
		parameters.lengthMs = fromNormalized(normalized, 1.0, 100.0);
		break;
	case kDensityId:
		parameters.density = fromNormalized(normalized, 100.0, 4000.0);
		break;
	case kRefreshId:
		parameters.refreshSeconds = fromNormalized(normalized, 0.1, 60.0);
		break;
	case kTransitionId:
		parameters.transitionMs = fromNormalized(normalized, 1.0, 2000.0);
		break;
	case kDecayId:
		parameters.decayDb = fromNormalized(normalized, -120.0, 0.0);
		break;
	case kVariationId:
		parameters.seed = 1ULL + static_cast<std::uint64_t>(
			std::llround(std::clamp(normalized, 0.0, 1.0)
				* 4294967294.0));
		break;
	case kBypassId:
		bypassed = normalized >= 0.5;
		return;
	default:
		return;
	}
	parametersDirty = true;
}

bool Processor::prepareCore()
{
	if (!core.prepare(currentSampleRate,
		static_cast<std::size_t>(currentChannels)))
		return false;
	parametersDirty = !core.setParameters(parameters);
	return !parametersDirty;
}
}
