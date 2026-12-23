#include "PluginEditor.h"
using namespace juce;

namespace {
const Colour night(0xff1b1a1f), ink(0xff0c0a0d), cream(0xfffff1d3), brass(0xfff0a53c),
             wood(0xff8a3a26), teal(0xff52c7b8), coral(0xfff26b5b), plum(0xff6f5a9e);
Font toonFont(float h) { return Font(FontOptions("Comic Sans MS", h, Font::bold)); }

void inked(Graphics& g, const Path& p, Colour fill, float thick = 3.0f) {
    g.setColour(fill); g.fillPath(p);
    g.setColour(ink);  g.strokePath(p, PathStrokeType(thick, PathStrokeType::curved, PathStrokeType::rounded));
}
}

Toon::Toon() {
    setColour(ComboBox::textColourId, ink);
    setColour(TextButton::textColourOffId, ink);
    setColour(TextButton::textColourOnId, ink);
    setColour(PopupMenu::backgroundColourId, cream);
    setColour(PopupMenu::textColourId, ink);
    setColour(PopupMenu::highlightedBackgroundColourId, brass);
    setColour(PopupMenu::highlightedTextColourId, ink);
}

Path Toon::wobble(Rectangle<float> r, bool round, int seed) {
    Random rnd(seed * 7919 + 17);
    Path base, out;
    if (round) base.addEllipse(r); else base.addRoundedRectangle(r, jmin(r.getHeight() * 0.4f, 14.0f));
    const float len = base.getLength();
    for (float d = 0; d < len; d += 12.0f) {
        auto pt = base.getPointAlongPath(d) + Point<float>(rnd.nextFloat() * 2.4f - 1.2f, rnd.nextFloat() * 2.4f - 1.2f);
        if (d == 0) out.startNewSubPath(pt); else out.lineTo(pt);
    }
    out.closeSubPath();
    return out.createPathWithRoundedCorners(6.0f);
}

void Toon::drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s) {
    auto area = Rectangle<int>(x, y, w, h).toFloat();
    const float d = jmin(area.getWidth(), area.getHeight()) - 8.0f;
    auto r = Rectangle<float>(d, d).withCentre(area.getCentre());
    const int seed = boil + s.getName().hashCode() % 1000;
    g.setColour(ink.withAlpha(0.5f)); g.fillEllipse(r.translated(3, 4));
    inked(g, wobble(r, true, seed), s.findColour(Slider::rotarySliderFillColourId), 3.5f);
    g.setColour(Colours::white.withAlpha(0.5f));
    g.fillEllipse(r.getX() + d * 0.2f, r.getY() + d * 0.13f, d * 0.22f, d * 0.12f);
    const float a = a0 + pos * (a1 - a0);
    const auto c = r.getCentre();
    Path needle;
    needle.startNewSubPath(c);
    needle.lineTo(c.getPointOnCircumference(d * 0.4f, a));
    g.setColour(ink); g.strokePath(needle, PathStrokeType(5.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.fillEllipse(Rectangle<float>(11, 11).withCentre(c));
}

void Toon::drawButtonBackground(Graphics& g, Button& b, const Colour&, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced(4.0f);
    if (down || b.getToggleState()) r = r.translated(1, 2);
    else { g.setColour(ink.withAlpha(0.6f)); g.fillRoundedRectangle(r.translated(3, 4), 12.0f); }
    const auto fill = b.getToggleState() ? teal : cream;
    inked(g, wobble(r, false, boil + b.getButtonText().length()), over ? fill.brighter(0.2f) : fill);
}

void Toon::drawComboBox(Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box) {
    inked(g, wobble(Rectangle<float>(0, 0, (float) w, (float) h).reduced(3.0f), false, boil + box.getNumItems()), cream);
    Path arrow;
    arrow.addTriangle(w - 20.0f, h * 0.4f, w - 8.0f, h * 0.4f, w - 14.0f, h * 0.68f);
    g.setColour(ink); g.fillPath(arrow);
}
Font Toon::getTextButtonFont(TextButton&, int) { return toonFont(17); }
Font Toon::getComboBoxFont(ComboBox&) { return toonFont(15); }
Font Toon::getPopupMenuFont() { return toonFont(16); }

void Stage::mouseDown(const MouseEvent& e) {
    for (auto id : { "position", "size" }) proc.apvts.getParameter(id)->beginChangeGesture();
    mouseDrag(e);
}
void Stage::mouseDrag(const MouseEvent& e) {
    proc.apvts.getParameter("position")->setValueNotifyingHost(jlimit(0.0f, 1.0f, e.position.x / getWidth()));
    proc.apvts.getParameter("size")->setValueNotifyingHost(jlimit(0.0f, 1.0f, 1.0f - e.position.y / getHeight()));
}
void Stage::mouseUp(const MouseEvent&) {
    for (auto id : { "position", "size" }) proc.apvts.getParameter(id)->endChangeGesture();
}

void Stage::paint(Graphics& g) {
    const float w = (float) getWidth(), h = (float) getHeight(), cx = w * 0.5f;
    g.setColour(Colour(0xff2b2933)); g.fillRoundedRectangle(getLocalBounds().toFloat(), 22.0f);
    g.setColour(ink); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 22.0f, 4.0f);

    // pedestal
    Path ped;
    ped.addQuadrilateral(cx - 120, h - 62, cx + 120, h - 62, cx + 104, h - 8, cx - 104, h - 8);
    inked(g, ped, Colour(0xff6b6670));
    // caja de madera
    Path box; box.addRoundedRectangle(cx - 70, h - 126, 150, 66, 8);
    inked(g, box, wood, 4);
    // ojos de la caja: parpadean y se abren con el volumen
    const bool blink = std::fmod(spin, 25.0f) < 0.6f;
    for (float ex : { cx - 25.0f, cx + 25.0f }) {
        Path eye; eye.addEllipse(ex - 9, h - 108, 18, blink ? 3.0f : 18.0f);
        inked(g, eye, cream, 2.5f);
        if (!blink) { g.setColour(ink); g.fillEllipse(ex - 4, h - 102, 8, 8); }
    }
    Path mouth; mouth.addPieSegment(cx - 14, h - 100 - bounce * 6, 30, 16 + bounce * 22, MathConstants<float>::halfPi, MathConstants<float>::pi * 1.5f, 0);
    inked(g, mouth, coral, 2.5f);
    // disco girando
    Path disc; disc.addEllipse(cx - 62, h - 148, 134, 34); inked(g, disc, Colour(0xff25232a), 3);
    g.setColour(brass); g.fillEllipse(cx - 14, h - 137, 38, 12);
    g.setColour(cream); g.fillEllipse(cx + 5 + 14 * std::cos(spin) - 3, h - 131 + 4 * std::sin(spin) - 2, 6, 4);
    // bocina (rebota con el audio)
    const float k = 1.0f + bounce * 0.12f;
    Path arm; arm.startNewSubPath(cx + 55, h - 135); arm.cubicTo(cx + 100, h - 190, cx + 40, h - 220, cx - 25, h - 205);
    g.setColour(ink); g.strokePath(arm, PathStrokeType(20, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour(brass); g.strokePath(arm, PathStrokeType(13, PathStrokeType::curved, PathStrokeType::rounded));
    const Point<float> m(cx - 75, h - 220);
    Path horn;
    for (int i = 0; i <= 12; ++i) {
        const float a = i * MathConstants<float>::twoPi / 12;
        const Point<float> p(m.x + std::sin(a) * 58 * k, m.y - std::cos(a) * 82 * k);
        const float am = a - MathConstants<float>::pi / 12;
        if (i == 0) horn.startNewSubPath(p);
        else horn.quadraticTo(m.x + std::sin(am) * 72 * k, m.y - std::cos(am) * 100 * k, p.x, p.y);
    }
    inked(g, horn, brass, 4);
    Path hole; hole.addEllipse(m.x - 22 * k, m.y - 34 * k, 44 * k, 68 * k); inked(g, hole, wood.darker(0.6f), 3);

    // una nota por cada grano activo
    const Colour colours[] = { teal, coral, brass, cream, plum.brighter() };
    for (int i = 0; i < GrainEngine::maxGrains; ++i) {
        const float age = proc.vizAge[(size_t) i];
        if (age < 0) continue;
        const float x = jlimit(20.0f, w - 20.0f, m.x + proc.vizPan[(size_t) i] * w * 0.4f * age + std::sin(i * 2.4f) * 70 * age);
        const float y = jlimit(20.0f, h - 20.0f, m.y - proc.vizPitch[(size_t) i] * 3.0f - std::cos(i * 1.7f) * 80 * age);
        const float s = 8.0f + 10.0f * std::sin(age * MathConstants<float>::pi);
        Path note;
        note.addEllipse(x - s * 0.5f, y, s, s * 0.75f);
        note.addRectangle(x + s * 0.35f, y - s * 1.3f, s * 0.18f, s * 1.6f);
        inked(g, note, colours[i % 5], 2);
    }
    // cursor XY
    const float px = proc.apvts.getParameter("position")->getValue() * w;
    const float py = (1.0f - proc.apvts.getParameter("size")->getValue()) * h;
    g.setColour(cream); g.drawEllipse(jlimit(4.0f, w - 24, px - 10), jlimit(4.0f, h - 24, py - 10), 20, 20, 3);
    g.setFont(toonFont(13));
    g.drawText(String::fromUTF8("arrastra: \xe2\x86\x94 posición  \xe2\x86\x95 tamaño"), getLocalBounds().reduced(12, 8), Justification::topRight);
}

namespace {
// Letras de dibujo animado: contorno grueso, colores y saltitos
void bubbleText(Graphics& g, const String& text, float x, float y, float h, float time, float amp) {
    const Font font = toonFont(h);
    const Colour colours[] = { coral, brass, teal, cream };
    for (int i = 0; i < text.length(); ++i) {
        const String c = text.substring(i, i + 1);
        GlyphArrangement ga; ga.addLineOfText(font, c, x, y + std::sin(time * 4.0f + i * 0.6f) * amp);
        Path p; ga.createPath(p);
        g.setColour(ink);
        g.strokePath(p, PathStrokeType(h * 0.22f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour(colours[i % 4]); g.fillPath(p);
        x += GlyphArrangement::getStringWidth(font, c) + h * 0.04f;
    }
}
}

void Canvas::paint(Graphics& g) {
    g.fillAll(night);
    bubbleText(g, "Expericiencia", 26, 52, 46, time, 2.5f);
    bubbleText(g, "creado por", 700, 24, 17, 0, 0);
    bubbleText(g, String::fromUTF8("Alejandro Feijo\xc3\xb3"), 700, 55, 28, time, 3.0f);
    g.setColour(cream); g.setFont(toonFont(13));
    for (int i = 0; i < names.size(); ++i) g.drawText(names[i], spots[i], Justification::centred);
}

ExpEditor::ExpEditor(ExpProcessor& p) : AudioProcessorEditor(p), proc(p), stage(p) {
    setLookAndFeel(&toon);
    addAndMakeVisible(canvas);
    canvas.addAndMakeVisible(stage);
    stage.setBounds(20, 112, 440, 338);

    auto knob = [this](const char* id, const char* label, int x, int y, Colour colour) {
        auto* s = knobs.add(new Slider(Slider::RotaryHorizontalVerticalDrag, Slider::NoTextBox));
        s->setName(id);
        s->setColour(Slider::rotarySliderFillColourId, colour);
        s->setPopupDisplayEnabled(true, true, this);
        canvas.addAndMakeVisible(s);
        s->setBounds(x, y, 84, 66);
        knobLinks.add(new AudioProcessorValueTreeState::SliderAttachment(proc.apvts, id, *s));
        s->setDoubleClickReturnValue(true, proc.apvts.getParameter(id)->convertFrom0to1(proc.apvts.getParameter(id)->getDefaultValue()));
        canvas.names.add(String::fromUTF8(label));
        canvas.spots.add({ x, y + 66, 84, 18 });
    };
    const char* grid[3][6][2] = {
        { {"size","Tama\xc3\xb1o"}, {"density","Densidad"}, {"position","Posici\xc3\xb3n"}, {"spray","Dispersi\xc3\xb3n"}, {"shape","Forma"}, {"humanize","Humanizar"} },
        { {"pitch","Tono"}, {"prand","Tono azar"}, {"reverse","Reversa"}, {"speed","Estirar"}, {"width","Ancho"}, {"feedback","Feedback"} },
        { {"drive","Saturar"}, {"crush","Romper"}, {"chorus","Coro"}, {"delay","Eco"}, {"reverb","Reverb"}, {"tone","Filtro"} } };
    const Colour rows[] = { teal, coral, brass };
    for (int row = 0; row < 3; ++row)
        for (int i = 0; i < 6; ++i)
            knob(grid[row][i][0], grid[row][i][1], 476 + i * 86, 122 + row * 114, rows[row]);
    const char* bottom[][2] = { {"lforate","LFO vel."}, {"lfoamt","LFO cant."}, {"comp","Compresor"}, {"mix","Mezcla"}, {"output","Salida"} };
    const int bx[] = { 476, 562, 734, 820, 906 };
    for (int i = 0; i < 5; ++i) knob(bottom[i][0], bottom[i][1], bx[i], 476, i < 2 ? plum.brighter() : cream);

    auto combo = [this](const char* id, Rectangle<int> r) {
        auto* c = combos.add(new ComboBox());
        c->addItemList(static_cast<AudioParameterChoice*>(proc.apvts.getParameter(id))->choices, 1);
        canvas.addAndMakeVisible(c); c->setBounds(r);
        comboLinks.add(new AudioProcessorValueTreeState::ComboBoxAttachment(proc.apvts, id, *c));
    };
    combo("scale", { 150, 478, 140, 34 });
    combo("division", { 150, 522, 140, 34 });
    combo("lfodest", { 648, 492, 86, 34 });

    canvas.names.add("LFO destino");
    canvas.spots.add({ 646, 472, 90, 18 });

    auto toggle = [this](const char* id, const char* text, Rectangle<int> r) {
        auto* b = toggles.add(new TextButton(text));
        b->setClickingTogglesState(true);
        canvas.addAndMakeVisible(b); b->setBounds(r);
        buttonLinks.add(new AudioProcessorValueTreeState::ButtonAttachment(proc.apvts, id, *b));
    };
    toggle("freeze", "Congelar", { 20, 476, 124, 40 });
    toggle("sync", "Sincronizar", { 20, 520, 124, 40 });
    canvas.names.add("Escala / ritmo");
    canvas.spots.add({ 150, 456, 140, 18 });

    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem(proc.getProgramName(i), i + 1);
    presetBox.setSelectedId(proc.getCurrentProgram() + 1, dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram(presetBox.getSelectedId() - 1); };
    canvas.addAndMakeVisible(presetBox);
    presetBox.setBounds(400, 24, 220, 38);

    setResizable(true, true);
    setResizeLimits(700, 392, 1500, 840);
    getConstrainer()->setFixedAspectRatio(1000.0 / 560.0);
    setSize(1000, 560);
    startTimerHz(30);
}

ExpEditor::~ExpEditor() { stopTimer(); setLookAndFeel(nullptr); }

void ExpEditor::resized() {
    canvas.setTransform({});
    canvas.setBounds(0, 0, 1000, 560);
    canvas.setTransform(AffineTransform::scale(getWidth() / 1000.0f));
}

void ExpEditor::timerCallback() {
    canvas.time += 1.0f / 30.0f;
    stage.bounce += (jmin(1.0f, proc.level.load() * 2.0f) - stage.bounce) * 0.4f;
    stage.spin += 0.18f;
    if (++tick % 4 == 0) { toon.boil = (toon.boil + 1) % 3; canvas.repaint(); }
    else { canvas.repaint(0, 0, 1000, 80); stage.repaint(); }
}
