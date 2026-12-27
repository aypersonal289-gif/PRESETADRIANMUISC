#include "../PluginProcessor.h"
#include <cstdio>
int main() {
  juce::ScopedJuceInitialiser_GUI gui; int bad = 0;
  for (double sr : {44100.0, 48000.0, 88200.0, 96000.0}) {
    Proc p; p.prepareToPlay(sr, 512);
    for (auto id : {"excOn", "dlyOn"}) p.state.getParameter(id)->setValueNotifyingHost(1);
    float peak = 0; bool finite = true; juce::MidiBuffer m; int pos = 0;
    for (int k = 0; k < 300; ++k) {
      juce::AudioBuffer<float> b(2, 1 + (k * 97) % 1024);
      for (int i = 0; i < b.getNumSamples(); ++i, ++pos) for (int c = 0; c < 2; ++c) b.setSample(c, i, 1.5f * (float) std::sin(pos * 6.283185 * 220 / sr));
      p.processBlock(b, m);
      for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i) { float v = b.getSample(c, i); finite &= std::isfinite(v); peak = std::max(peak, std::abs(v)); }
    }
    bool ok = finite && peak > 0.01f && peak <= 1.0f; bad += !ok;
    std::printf("%.0f Hz pico=%.3f %s\n", sr, peak, ok ? "OK" : "FALLO");
  }
  return bad;
}
