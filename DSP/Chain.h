#pragma once
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_processors/juce_audio_processors.h>
struct Chain {
  using F = juce::dsp::IIR::Filter<float>; using C = juce::dsp::IIR::Coefficients<float>;
  using Stereo = juce::dsp::ProcessorDuplicator<F, C>;
  Stereo eq[6]; juce::dsp::Compressor<float> comp; juce::dsp::Limiter<float> lim;
  juce::Reverb rev; juce::dsp::DelayLine<float> dly{400000}, pre{40000};
  F side[2], exc[2]; juce::AudioBuffer<float> wet; double sr = 44100; float env = 0, dtime = 0;
  void prepare(double r, int n) {
    sr = r; juce::dsp::ProcessSpec s{r, (juce::uint32) n, 2};
    for (auto& f : eq) { *f.state = *C::makeAllPass(r, 1000.f); f.prepare(s); }
    comp.prepare(s); lim.prepare(s); dly.prepare(s); pre.prepare(s); rev.setSampleRate(r);
    for (int c = 0; c < 2; ++c) { side[c].coefficients = C::makeHighPass(r, 6500.f); side[c].reset();
      exc[c].coefficients = C::makeHighPass(r, 3000.f); exc[c].reset(); }
    wet.setSize(2, n); env = 0; dtime = 0; rev.reset();
  }
  template <class P> void process(juce::AudioBuffer<float>& b, P p, double bpm) {
    const int n = b.getNumSamples(); auto on = [&](const char* id) { return p(id) > 0.5f; };
    b.applyGain(juce::Decibels::decibelsToGain(p("in")));
    juce::dsp::AudioBlock<float> blk(b); juce::dsp::ProcessContextReplacing<float> ctx(blk);
    auto g = [&](const char* id) { return juce::Decibels::decibelsToGain(p(id)); };
    if (on("eqOn")) {
      using A = juce::dsp::IIR::ArrayCoefficients<float>;
      *eq[0].state = A::makeHighPass(sr, p("hpf"));
      *eq[1].state = A::makeLowShelf(sr, 150.f, .707f, g("low"));
      *eq[2].state = A::makePeakFilter(sr, p("midF"), p("midQ"), g("mid"));
      *eq[3].state = A::makePeakFilter(sr, 4000.f, .9f, g("high"));
      *eq[4].state = A::makeHighShelf(sr, 11000.f, .707f, g("air"));
      *eq[5].state = A::makeLowPass(sr, p("lpf"));
      for (auto& f : eq) f.process(ctx);
    }
    if (on("compOn")) {
      comp.setThreshold(p("thr")); comp.setRatio(p("ratio")); comp.setAttack(p("att")); comp.setRelease(p("rel"));
      comp.process(ctx); b.applyGain(g("makeup"));
    }
    if (on("deOn")) {
      for (auto& f : side) *f.coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass(sr, p("deF"));
      const float decay = (float) std::exp(-1.0 / (0.05 * sr)), thr = p("deThr"), range = p("deRange");
      for (int i = 0; i < n; ++i) {
        float h[2]; float peak = 0;
        for (int c = 0; c < 2; ++c) { h[c] = side[c].processSample(b.getSample(c, i)); peak = std::max(peak, std::abs(h[c])); }
        env = std::max(peak, env * decay);
        const float cut = juce::jlimit(0.f, range, juce::Decibels::gainToDecibels(env) - thr);
        const float k = 1.f - juce::Decibels::decibelsToGain(-cut);
        for (int c = 0; c < 2; ++c) b.setSample(c, i, on("deListen") ? h[c] : b.getSample(c, i) - k * h[c]);
      }
    }
    if (on("excOn")) {
      const int mode = (int) p("excMode"); const float freq = mode == 0 ? 700.f : mode == 1 ? 3000.f : 8000.f;
      const float amt = p("excAmt") * .01f;
      for (int c = 0; c < 2; ++c) {
        *exc[c].coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass(sr, freq);
        auto* d = b.getWritePointer(c);
        for (int i = 0; i < n; ++i) d[i] += amt * .5f * std::tanh(4.f * exc[c].processSample(d[i]));
      }
    }
    if (on("dlyOn")) {
      const float beats[] = {1.f, .5f, .75f, .25f};
      const float target = (float) (sr * juce::jmin(2.0, on("dlySync") ? 60.0 / bpm * beats[(int) p("dlyDiv")] : p("dlyMs") * .001));
      if (dtime <= 0) dtime = target;
      const float fb = p("dlyFb") * .01f, mix = p("dlyMix") * .01f; const bool ping = on("ping");
      for (int i = 0; i < n; ++i) {
        dtime += .001f * (target - dtime);
        const float l = dly.popSample(0, dtime), r = dly.popSample(1, dtime);
        const float x = b.getSample(0, i), y = b.getSample(1, i);
        dly.pushSample(0, ping ? .5f * (x + y) + fb * r : x + fb * l);
        dly.pushSample(1, ping ? fb * l : y + fb * r);
        b.addSample(0, i, mix * l); b.addSample(1, i, mix * r);
      }
    }
    if (on("revOn")) {
      const float pd = (float) (sr * p("pre") * .001);
      for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) { pre.pushSample(c, b.getSample(c, i)); wet.setSample(c, i, pre.popSample(c, pd)); }
      juce::Reverb::Parameters rp; rp.roomSize = p("size"); rp.damping = p("damp"); rp.wetLevel = .33f; rp.dryLevel = 0;
      rev.setParameters(rp); rev.processStereo(wet.getWritePointer(0), wet.getWritePointer(1), n);
      for (int c = 0; c < 2; ++c) b.addFrom(c, 0, wet, c, 0, n, p("revMix") * .01f);
    }
    b.applyGain(g("out"));
    if (on("limOn")) { lim.setThreshold(-1.f); lim.setRelease(80.f); lim.process(ctx);
      for (int c = 0; c < 2; ++c) juce::FloatVectorOperations::clip(b.getWritePointer(c), b.getReadPointer(c), -.99f, .99f, n); }
  }
};
