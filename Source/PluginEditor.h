#pragma once
#include "PluginProcessor.h"

// Trazo "dibujado a mano": contornos temblorosos que cambian unas 7 veces por segundo
struct Toon : juce::LookAndFeel_V4 {
    int boil = 0;
    Toon();
    static juce::Path wobble(juce::Rectangle<float>, bool round, int seed);
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getTextButtonFont(juce::TextButton&, int) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
};

// Escenario animado: gramófono + notas (una por grano). Arrastrar = XY (posición / tamaño)
struct Stage : juce::Component {
    Stage(ExpProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    ExpProcessor& proc;
    float spin = 0, bounce = 0;
};

struct Canvas : juce::Component {
    void paint(juce::Graphics&) override;
    float time = 0; int boil = 0;
    juce::StringArray names; juce::Array<juce::Rectangle<int>> spots;
};

class ExpEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit ExpEditor(ExpProcessor&);
    ~ExpEditor() override;
    void resized() override;
private:
    void timerCallback() override;
    ExpProcessor& proc;
    Toon toon;
    Canvas canvas;
    Stage stage;
    juce::OwnedArray<juce::Slider> knobs;
    juce::OwnedArray<juce::ComboBox> combos;
    juce::OwnedArray<juce::TextButton> toggles;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> knobLinks;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboLinks;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonLinks;
    juce::ComboBox presetBox;
    int tick = 0;
};
