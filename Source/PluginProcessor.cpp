#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {
struct P { const char* id; const char* name; float lo, hi, def, skew; };
const P floats[] = {
    {"size","Tamaño (ms)",10,500,120,0.5f}, {"density","Densidad",1,60,18,0.5f}, {"position","Posición (ms)",0,4000,250,0.4f},
    {"spray","Dispersión (ms)",0,1000,60,0.4f}, {"pitch","Tono",-24,24,0,1}, {"prand","Tono al azar",0,12,0,1},
    {"reverse","Reversa",0,1,0,1}, {"speed","Estirar",-1,2,1,1}, {"width","Ancho",0,1,0.7f,1}, {"feedback","Feedback",0,0.92f,0.2f,1},
    {"shape","Forma",0,1,0.5f,1}, {"humanize","Humanizar",0,1,0.2f,1}, {"drive","Saturar",0,1,0,1}, {"crush","Romper",0,1,0,1},
    {"chorus","Coro",0,1,0,1}, {"delay","Eco",0,1,0,1}, {"reverb","Reverb",0,1,0.2f,1}, {"tone","Filtro",-1,1,0,1},
    {"comp","Compresor",0,1,0.2f,1}, {"lforate","LFO vel.",0.02f,12,0.5f,0.4f}, {"lfoamt","LFO cant.",0,1,0,1},
    {"mix","Mezcla",0,1,0.5f,1}, {"output","Salida (dB)",-24,12,0,1} };

// Presets propios. Orden: size,density,position,spray,pitch,prand,reverse,speed,feedback,reverb,delay,scale,sync
struct Preset { const char* name; float x[13]; };
const char* presetIds[13] = {"size","density","position","spray","pitch","prand","reverse","speed","feedback","reverb","delay","scale","sync"};
const Preset presets[] = {
    {"Inicio",            {120,18,250,60,0,0,0,1,0.2f,0.2f,0,0,0}},
    {"Nube suave",        {320,30,500,300,0,0,0.2f,1,0.45f,0.6f,0,0,0}},
    {"Coro de cristal",   {180,25,200,100,12,12,0.1f,1,0.35f,0.55f,0.2f,5,0}},
    {"Tartamudeo",        {90,8,500,0,0,0,0,1,0.3f,0.1f,0.2f,0,1}},
    {"Cinta al reves",    {400,6,600,50,0,0,1,1,0.3f,0.35f,0,0,0}},
    {"Camara lenta",      {250,24,300,40,0,0,0,0.4f,0.2f,0.4f,0,0,0}},
    {"Lluvia pentatonica",{70,22,400,350,7,12,0.2f,1,0.4f,0.5f,0.35f,4,0}},
    {"Abismo",            {450,14,900,400,-12,0,0.3f,0.7f,0.65f,0.7f,0,0,0}} };
}

juce::AudioProcessorValueTreeState::ParameterLayout ExpProcessor::layout() {
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    for (auto& p : floats)
        l.add(std::make_unique<AudioParameterFloat>(ParameterID { p.id, 1 }, String::fromUTF8(p.name),
              NormalisableRange<float>(p.lo, p.hi, 0.0f, p.skew), p.def));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID { "scale", 1 }, "Escala",
          StringArray { "Libre", "Cromatica", "Mayor", "Menor", "Pentatonica", "Octavas" }, 0));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID { "division", 1 }, "Ritmo", StringArray { "1/4", "1/8", "1/8T", "1/16", "1/32" }, 1));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID { "lfodest", 1 }, "LFO destino", StringArray { "Posicion", "Tono", "Tamano", "Filtro" }, 0));
    l.add(std::make_unique<AudioParameterBool>(ParameterID { "sync", 1 }, "Sincronizar", false));
    l.add(std::make_unique<AudioParameterBool>(ParameterID { "freeze", 1 }, "Congelar", false));
    return l;
}

ExpProcessor::ExpProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "EXPERICIENCIA", layout()) {
    for (auto& a : vizAge) a = -1.0f;
}

bool ExpProcessor::isBusesLayoutSupported(const BusesLayout& b) const {
    const auto out = b.getMainOutputChannelSet();
    return out == b.getMainInputChannelSet() && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void ExpProcessor::prepareToPlay(double rate, int) {
    sr = rate;
    engine.prepare(rate);
    juce::dsp::ProcessSpec spec { rate, 512, 2 };
    chorus.prepare(spec); comp.prepare(spec); filter.prepare(spec);
    echo.setMaximumDelayInSamples((int) (rate * 3.0)); echo.prepare(spec);
    chorus.reset(); comp.reset(); filter.reset(); echo.reset();
    reverb.setSampleRate(rate); reverb.reset();
    wet.setSize(2, 512);
    mix.reset(rate, 0.03); gain.reset(rate, 0.03); echoTime.reset(rate, 0.2);
    mix.setCurrentAndTargetValue(v("mix"));
    gain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(v("output")));
    echoTime.setCurrentAndTargetValue((float) (rate * 0.375));
    lastStep = -1;
}

void ExpProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    double bpm = 120, ppq = 0; bool playing = false;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition()) {
            bpm = pos->getBpm().orFallback(120.0);
            ppq = pos->getPpqPosition().orFallback(0.0);
            playing = pos->getIsPlaying();
        }
    // FL Studio cambia el tamaño de bloque: se procesa en trozos de 512 como máximo
    juce::dsp::AudioBlock<float> block(buffer);
    for (size_t start = 0; start < block.getNumSamples(); start += 512) {
        const auto n = juce::jmin((size_t) 512, block.getNumSamples() - start);
        processChunk(block.getSubBlock(start, n), bpm, ppq + (double) start * bpm / (60.0 * sr), playing);
    }
}

void ExpProcessor::processChunk(juce::dsp::AudioBlock<float> io, double bpm, double ppq, bool playing) {
    const int n = (int) io.getNumSamples();
    const bool stereo = io.getNumChannels() > 1;
    float* L = io.getChannelPointer(0);
    float* R = io.getChannelPointer(stereo ? 1 : 0);
    float* wl = wet.getWritePointer(0);
    float* wr = wet.getWritePointer(1);

    GrainParams p;
    p.sizeMs = v("size"); p.density = v("density"); p.positionMs = v("position"); p.sprayMs = v("spray");
    p.pitch = v("pitch"); p.pitchRandom = v("prand"); p.reverse = v("reverse"); p.speed = v("speed");
    p.width = v("width"); p.feedback = v("feedback"); p.shape = v("shape"); p.humanize = v("humanize");
    p.scale = (int) v("scale"); p.freeze = v("freeze") > 0.5f;

    const float lfo = (float) std::sin(lfoPhase * juce::MathConstants<double>::twoPi) * v("lfoamt");
    lfoPhase = std::fmod(lfoPhase + v("lforate") * n / sr, 1.0);
    const int dest = (int) v("lfodest");
    float tone = v("tone");
    if (dest == 0) p.positionMs = juce::jlimit(0.0f, 4000.0f, p.positionMs + lfo * 800.0f);
    if (dest == 1) p.pitch += lfo * 12.0f;
    if (dest == 2) p.sizeMs = juce::jlimit(10.0f, 500.0f, p.sizeMs * std::pow(2.0f, lfo * 2.0f));
    if (dest == 3) tone = juce::jlimit(-1.0f, 1.0f, tone + lfo);

    const bool sync = v("sync") > 0.5f;
    const double divs[] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 0.125 };
    const double div = divs[(int) v("division")];
    const double beatInc = bpm / (60.0 * sr);
    if (sync) p.positionMs = (float) juce::jmin(4000.0, juce::jmax(1.0, std::round(p.positionMs * bpm / 60000.0 / div)) * div * 60000.0 / bpm);
    if (!playing) ppq = freeBeat;
    freeBeat = ppq + n * beatInc;

    const float drive = v("drive"), crush = v("crush");
    const int hold = 1 + (int) (crush * crush * 24.0f);
    const float steps = std::pow(2.0f, 15.0f - crush * 11.0f);

    for (int i = 0; i < n; ++i) {
        int trigger = -1;
        if (sync) {
            const auto step = (long long) std::floor((ppq + i * beatInc) / div);
            trigger = step != lastStep ? 1 : 0;
            lastStep = step;
        }
        float l, r;
        engine.process(L[i], R[i], l, r, p, trigger);
        if (drive > 0) {
            const float k = 1.0f + drive * 8.0f, norm = 1.0f / std::sqrt(k);
            l = std::tanh(l * k) * norm; r = std::tanh(r * k) * norm;
        }
        if (crush > 0) {
            if (++holdCount >= hold) { holdCount = 0; held[0] = std::round(l * steps) / steps; held[1] = std::round(r * steps) / steps; }
            l = held[0]; r = held[1];
        }
        wl[i] = l; wr[i] = r;
    }

    auto wetBlock = juce::dsp::AudioBlock<float>(wet).getSubBlock(0, (size_t) n);
    juce::dsp::ProcessContextReplacing<float> ctx(wetBlock);

    chorus.setRate(0.8f); chorus.setDepth(0.35f); chorus.setCentreDelay(9.0f); chorus.setFeedback(0.1f);
    chorus.setMix(v("chorus") * 0.6f);
    chorus.process(ctx);

    const float echoAmt = v("delay");
    echoTime.setTargetValue((float) juce::jmin(sr * 2.9, sr * 60.0 / bpm * 0.75)); // corchea con puntillo
    for (int i = 0; i < n; ++i) {
        const float t = echoTime.getNextValue();
        for (int ch = 0; ch < 2; ++ch) {
            float* d = wet.getWritePointer(ch);
            const float out = echo.popSample(ch, t);
            echo.pushSample(ch, d[i] + out * 0.45f);
            d[i] += out * echoAmt;
        }
    }

    if (std::abs(tone) > 0.02f) {
        const bool low = tone < 0;
        filter.setType(low ? juce::dsp::StateVariableTPTFilterType::lowpass : juce::dsp::StateVariableTPTFilterType::highpass);
        const float cutoff = low ? 20000.0f * std::pow(0.01f, -tone) : 20.0f * std::pow(200.0f, tone);
        filter.setCutoffFrequency(juce::jmin(cutoff, (float) sr * 0.45f));
        filter.process(ctx);
    }

    const float rv = v("reverb");
    juce::Reverb::Parameters rp;
    rp.roomSize = 0.6f + rv * 0.35f; rp.damping = 0.4f; rp.width = 1.0f;
    rp.wetLevel = rv * 0.4f; rp.dryLevel = 0.5f * (1.0f - rv * 0.5f); // dryLevel 0.5 = ganancia unidad en JUCE
    reverb.setParameters(rp);
    reverb.processStereo(wl, wr, n);

    const float c = v("comp");
    if (c > 0.001f) {
        comp.setThreshold(-30.0f * c); comp.setRatio(1.0f + 5.0f * c); comp.setAttack(8.0f); comp.setRelease(120.0f);
        comp.process(ctx);
        wetBlock.multiplyBy(juce::Decibels::decibelsToGain(9.0f * c));
    }

    mix.setTargetValue(v("mix"));
    gain.setTargetValue(juce::Decibels::decibelsToGain(v("output")));
    auto soft = [](float x) { // limitador suave: solo actúa por encima de 0.8
        const float a = std::abs(x);
        return a <= 0.8f ? x : std::copysign(0.8f + 0.2f * std::tanh((a - 0.8f) * 5.0f), x);
    };
    float peak = 0;
    for (int i = 0; i < n; ++i) {
        const float m = mix.getNextValue(), g = gain.getNextValue();
        const float w0 = stereo ? wl[i] : 0.5f * (wl[i] + wr[i]);
        const float outL = soft((L[i] * (1 - m) + w0 * m) * g);
        const float outR = soft((R[i] * (1 - m) + wr[i] * m) * g);
        L[i] = outL;
        if (stereo) R[i] = outR;
        peak = juce::jmax(peak, std::abs(outL));
    }
    level = peak;
    for (int i = 0; i < GrainEngine::maxGrains; ++i) {
        const auto& g = engine.grain(i);
        vizAge[(size_t) i] = g.on ? (float) g.age / (float) g.len : -1.0f;
        vizPan[(size_t) i] = g.pan;
        vizPitch[(size_t) i] = g.semis;
    }
}

int ExpProcessor::getNumPrograms() { return (int) std::size(presets); }
const juce::String ExpProcessor::getProgramName(int i) { return juce::isPositiveAndBelow(i, getNumPrograms()) ? presets[i].name : ""; }

void ExpProcessor::setCurrentProgram(int i) {
    if (!juce::isPositiveAndBelow(i, getNumPrograms()) || i == program) return; // evita que el host borre ajustes guardados
    program = i;
    for (auto* param : getParameters()) param->setValueNotifyingHost(param->getDefaultValue());
    for (int k = 0; k < 13; ++k)
        if (auto* param = apvts.getParameter(presetIds[k]))
            param->setValueNotifyingHost(param->convertTo0to1(presets[i].x[k]));
}

void ExpProcessor::getStateInformation(juce::MemoryBlock& dest) {
    auto state = apvts.copyState();
    state.setProperty("program", program, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, dest);
}

void ExpProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType())) {
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
            program = apvts.state.getProperty("program", 0);
        }
}

juce::AudioProcessorEditor* ExpProcessor::createEditor() { return new ExpEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ExpProcessor(); }
