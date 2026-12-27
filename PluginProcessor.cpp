#include "PluginProcessor.h"
#include "PluginEditor.h"
Proc::Proc() : AudioProcessor(BusesProperties().withInput("In", juce::AudioChannelSet::stereo()).withOutput("Out", juce::AudioChannelSet::stereo())),
  state(*this, &undo, "PA", layout()) {}
juce::AudioProcessorValueTreeState::ParameterLayout Proc::layout() {
  juce::AudioProcessorValueTreeState::ParameterLayout l;
  auto f = [&](const char* id, const char* name, float a, float b, float d) {
    l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id, 1}, name, juce::NormalisableRange<float>(a, b, .01f), d)); };
  auto t = [&](const char* id, const char* name, bool d) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id, 1}, name, d)); };
  auto c = [&](const char* id, const char* name, juce::StringArray s) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{id, 1}, name, s, 0)); };
  t("bypass","Bypass",false); f("in","Input",-24,24,0);
  t("eqOn","EQ",true); f("hpf","HPF",20,500,80); f("low","Low",-12,12,0); f("mid","Mid",-12,12,0); f("midF","Mid Freq",200,5000,1000);
  f("midQ","Mid Q",.2f,8,1); f("high","High",-12,12,0); f("air","Air",-12,12,0); f("lpf","LPF",2000,20000,20000);
  t("compOn","Comp",true); f("thr","Threshold",-60,0,-18); f("ratio","Ratio",1,20,4); f("att","Attack",.1f,200,10); f("rel","Release",10,1000,100); f("makeup","Makeup",0,24,0);
  t("deOn","DeEsser",true); f("deF","DeEss Freq",3000,12000,6500); f("deThr","DeEss Thr",-60,0,-28); f("deRange","DeEss Range",0,24,12); t("deListen","Listen",false);
  t("excOn","Exciter",false); c("excMode","Exc Mode",{"Warm","Bright","Air"}); f("excAmt","Amount",0,100,40);
  t("dlyOn","Delay",false); t("dlySync","Sync",true); c("dlyDiv","Division",{"1/4","1/8","1/8 dot","1/16"}); f("dlyMs","Time ms",20,1000,110);
  f("dlyFb","Feedback",0,90,35); f("dlyMix","Delay Mix",0,100,30); t("ping","Ping Pong",false);
  t("revOn","Reverb",true); f("size","Size",0,1,.7f); f("damp","Damping",0,1,.4f); f("pre","PreDelay",0,200,20); f("revMix","Reverb Mix",0,100,25);
  f("out","Output",-24,24,0); t("limOn","Limiter",true);
  return l;
}
void Proc::processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer&) {
  juce::ScopedNoDenormals nd;
  auto p = [this](const char* id) { return state.getRawParameterValue(id)->load(); };
  if (p("bypass") > .5f) return;
  double bpm = 120; if (auto* h = getPlayHead()) if (auto pos = h->getPosition()) bpm = pos->getBpm().orFallback(120.0);
  const int max = chain.wet.getNumSamples();
  for (int s = 0; max > 0 && s < b.getNumSamples(); s += max) {
    juce::AudioBuffer<float> part(b.getArrayOfWritePointers(), 2, s, std::min(max, b.getNumSamples() - s));
    chain.process(part, p, bpm);
  }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Proc(); }
juce::AudioProcessorEditor* Proc::createEditor() { return new Editor(*this); }
