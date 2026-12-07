// STUB — DSP agent replaces this file.
#include "EmberSaturator.h"
struct EmberSaturator::Impl {};
void EmberSaturator::prepare (double, int, int) {}
void EmberSaturator::setQuality (int) {}
void EmberSaturator::reset() {}
void EmberSaturator::setParams (const Params&) {}
void EmberSaturator::process (juce::dsp::AudioBlock<float>&) {}
int EmberSaturator::getLatencySamples() const { return 0; }
float EmberSaturator::transfer (float x, float heat, Mode) { return std::tanh (x * juce::Decibels::decibelsToGain (heat * 36.0f)); }
