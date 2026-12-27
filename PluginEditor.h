#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
struct Editor : juce::AudioProcessorEditor {
  Proc& proc; juce::GenericAudioProcessorEditor panel; juce::TextButton u{"Undo"}, r{"Redo"}, save{"Guardar preset"}, load{"Cargar preset"};
  std::unique_ptr<juce::FileChooser> fc;
  Editor(Proc& p) : AudioProcessorEditor(p), proc(p), panel(p) {
    auto& lf = getLookAndFeel();
    lf.setColour(juce::ResizableWindow::backgroundColourId, juce::Colour(0xff0d0b18));
    lf.setColour(juce::Slider::thumbColourId, juce::Colour(0xff8b3dff));
    lf.setColour(juce::Slider::trackColourId, juce::Colour(0xff2f6bff));
    for (auto* c : std::initializer_list<juce::Component*>{&panel, &u, &r, &save, &load}) addAndMakeVisible(c);
    u.onClick = [this] { proc.undo.undo(); }; r.onClick = [this] { proc.undo.redo(); };
    save.onClick = [this] { choose(true); }; load.onClick = [this] { choose(false); };
    setSize(640, 700);
  }
  void choose(bool saving) {
    fc = std::make_unique<juce::FileChooser>("Preset", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.pamuisc");
    using B = juce::FileBrowserComponent;
    fc->launchAsync(B::canSelectFiles | (saving ? B::saveMode | B::warnAboutOverwriting : B::openMode), [this, saving](const juce::FileChooser& c) {
      auto f = c.getResult(); if (f == juce::File()) return;
      juce::MemoryBlock m;
      if (saving) { proc.getStateInformation(m); f.withFileExtension("pamuisc").replaceWithData(m.getData(), m.getSize()); }
      else if (f.loadFileAsData(m)) proc.setStateInformation(m.getData(), (int) m.getSize());
    });
  }
  void paint(juce::Graphics& g) override {
    g.fillAll(juce::Colour(0xff0d0b18)); g.setColour(juce::Colour(0xffb78cff)); g.setFont(26.f);
    g.drawText("PRESET ADRIANMUISC", 0, 6, getWidth(), 30, juce::Justification::centred);
    g.setColour(juce::Colours::cyan); g.setFont(13.f);
    g.drawText("VOCAL PROFESSIONAL SUITE", 0, 36, getWidth(), 18, juce::Justification::centred);
  }
  void resized() override {
    auto a = getLocalBounds().withTrimmedTop(60); auto bar = a.removeFromBottom(40).reduced(6);
    for (auto* b : {&u, &r, &save, &load}) b->setBounds(bar.removeFromLeft(getWidth() / 4 - 4).reduced(3, 0));
    panel.setBounds(a);
  }
};
