#pragma once

#include "public.sdk/source/vst/vstaudioeffect.h"

#include "velvet/processor.h"

namespace dynamic_velvet
{
class Processor final : public Steinberg::Vst::AudioEffect
{
public:
	Processor();

	static Steinberg::FUnknown* createInstance(void*);

	Steinberg::tresult PLUGIN_API initialize(
		Steinberg::FUnknown* context) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setBusArrangements(
		Steinberg::Vst::SpeakerArrangement* inputs, Steinberg::int32 numInputs,
		Steinberg::Vst::SpeakerArrangement* outputs, Steinberg::int32 numOutputs) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setupProcessing(
		Steinberg::Vst::ProcessSetup& setup) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API canProcessSampleSize(
		Steinberg::int32 symbolicSampleSize) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setActive(Steinberg::TBool state) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API process(
		Steinberg::Vst::ProcessData& data) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) SMTG_OVERRIDE;

private:
	void applyParameterChanges(
		Steinberg::Vst::IParameterChanges* changes) noexcept;
	void setNormalized(Steinberg::Vst::ParamID id,
		Steinberg::Vst::ParamValue normalized) noexcept;
	bool prepareCore();

	velvet::Processor core;
	velvet::Parameters parameters;
	double currentSampleRate = 48000.0;
	Steinberg::int32 currentChannels = 2;
	bool parametersDirty = true;
	bool bypassed = false;
};
}
