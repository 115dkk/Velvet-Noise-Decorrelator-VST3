#include "public.sdk/source/main/pluginfactory.h"

#include "plugin_controller.h"
#include "plugin_ids.h"
#include "plugin_processor.h"

#define PLUGIN_VERSION "1.0.0"

using namespace Steinberg;

BEGIN_FACTORY_DEF(
	"115dkk",
	"https://github.com/115dkk/Velvet-Noise-Decorrelator-VST3",
	"https://github.com/115dkk/Velvet-Noise-Decorrelator-VST3/issues")

DEF_CLASS2(
	INLINE_UID_FROM_FUID(dynamic_velvet::ProcessorUID),
	PClassInfo::kManyInstances,
	kVstAudioEffectClass,
	"Dynamic Velvet Decorrelator",
	Vst::kDistributable,
	"Fx|Spatial",
	PLUGIN_VERSION,
	kVstVersionString,
	dynamic_velvet::Processor::createInstance)

DEF_CLASS2(
	INLINE_UID_FROM_FUID(dynamic_velvet::ControllerUID),
	PClassInfo::kManyInstances,
	kVstComponentControllerClass,
	"Dynamic Velvet Decorrelator Controller",
	0,
	"",
	PLUGIN_VERSION,
	kVstVersionString,
	dynamic_velvet::Controller::createInstance)

END_FACTORY
