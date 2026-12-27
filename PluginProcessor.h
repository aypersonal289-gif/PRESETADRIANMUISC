#pragma once
#include "DSP/Chain.h"
struct Proc : juce::AudioProcessor {
  juce::UndoManager undo; juce::AudioProcessorValueTreeState state; Chain chain;
  Proc();
  static juce::AudioProcessorValueTreeState::ParameterLayout layout();
  void prepareToPlay(double r, int n) override { chain.prepare(r, n); }
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout& l) const override {
    return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo() && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "PRESET ADRIANMUISC"; }
  bool acceptsMidi() const override { return false; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 8.0; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}
  juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter("bypass"); }
  void getStateInformation(juce::MemoryBlock& m) override { if (auto x = state.copyState().createXml()) copyXmlToBinary(*x, m); }
  void setStateInformation(const void* d, int s) override {
    if (auto x = getXmlFromBinary(d, s)) if (x->hasTagName(state.state.getType())) state.replaceState(juce::ValueTree::fromXml(*x)); }
};
