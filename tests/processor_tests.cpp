#include "velvet/processor.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

namespace
{
void deterministicAcrossBlockSizes()
{
	velvet::Parameters parameters;
	parameters.seed = 123456789;
	parameters.refreshSeconds = 0.02;
	parameters.transitionMs = 5.0;

	velvet::Processor whole;
	velvet::Processor split;
	assert(whole.prepare(48000.0, 2));
	assert(split.prepare(48000.0, 2));
	assert(whole.setParameters(parameters));
	assert(split.setParameters(parameters));

	constexpr std::size_t Frames = 4096;
	std::vector<double> inL(Frames);
	std::vector<double> inR(Frames);
	for (std::size_t i = 0; i < Frames; ++i)
	{
		inL[i] = std::sin(static_cast<double>(i) * 0.031);
		inR[i] = std::cos(static_cast<double>(i) * 0.019);
	}
	std::vector<double> outWholeL(Frames);
	std::vector<double> outWholeR(Frames);
	std::vector<double> outSplitL(Frames);
	std::vector<double> outSplitR(Frames);
	const double* wholeIn[] = {inL.data(), inR.data()};
	double* wholeOut[] = {outWholeL.data(), outWholeR.data()};
	whole.process(wholeOut, wholeIn, Frames);

	const std::size_t blocks[] = {17, 31, 64, 127, 5, 509};
	std::size_t offset = 0;
	std::size_t block = 0;
	while (offset < Frames)
	{
		const std::size_t count = std::min(blocks[block++ % 6], Frames - offset);
		const double* input[] = {inL.data() + offset, inR.data() + offset};
		double* output[] = {outSplitL.data() + offset, outSplitR.data() + offset};
		split.process(output, input, count);
		offset += count;
	}

	for (std::size_t i = 0; i < Frames; ++i)
	{
		assert(std::abs(outWholeL[i] - outSplitL[i]) < 1e-12);
		assert(std::abs(outWholeR[i] - outSplitR[i]) < 1e-12);
	}
}

void normalizedAndDecorrelated()
{
	velvet::Processor processor;
	assert(processor.prepare(48000.0, 4));
	velvet::Parameters parameters;
	parameters.dynamic = false;
	parameters.seed = 0xc001d00d;
	assert(processor.setParameters(parameters));

	const velvet::Statistics statistics = processor.statistics();
	assert(statistics.tapsPerChannel >= 29);
	assert(statistics.tapsPerChannel <= 31);
	assert(processor.activeTapCount(0) == statistics.tapsPerChannel);
	assert(std::abs(statistics.minimumEnergy - 1.0) < 1e-12);
	assert(std::abs(statistics.maximumEnergy - 1.0) < 1e-12);
	assert(statistics.maximumZeroLagCorrelation < 0.8);
}

void smoothDynamicTransition()
{
	velvet::Processor processor;
	assert(processor.prepare(48000.0, 1));
	velvet::Parameters parameters;
	parameters.refreshSeconds = 0.01;
	parameters.transitionMs = 5.0;
	parameters.seed = 42;
	assert(processor.setParameters(parameters));

	constexpr std::size_t Frames = 4096;
	std::vector<double> input(Frames, 1.0);
	std::vector<double> output(Frames);
	const double* inputs[] = {input.data()};
	double* outputs[] = {output.data()};
	processor.process(outputs, inputs, Frames);

	double largestStep = 0.0;
	for (std::size_t i = 1; i < Frames; ++i)
	{
		assert(std::isfinite(output[i]));
		largestStep = std::max(largestStep, std::abs(output[i] - output[i - 1]));
	}
	assert(largestStep < 2.0);
}
}

int main()
{
	deterministicAcrossBlockSizes();
	normalizedAndDecorrelated();
	smoothDynamicTransition();
	std::cout << "velvet processor tests passed\n";
	return 0;
}
