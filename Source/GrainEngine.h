// Motor granular en C++ puro (sin JUCE), para poder probarlo por separado.
#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>

struct GrainParams {
    float sizeMs = 120, density = 18, positionMs = 250, sprayMs = 60, pitch = 0, pitchRandom = 0;
    float reverse = 0, speed = 1, width = 0.7f, feedback = 0.2f, shape = 0.5f, humanize = 0.2f;
    int scale = 0;
    bool freeze = false;
};

class GrainEngine {
public:
    static constexpr int maxGrains = 64;
    struct Grain { bool on = false; double read = 0, step = 1; int age = 0, len = 1; float gl = 0, gr = 0, pan = 0, semis = 0; };

    void prepare(double sampleRate) {
        sr = sampleRate;
        size = (int) (sr * 10.0);
        for (auto& b : buf) b.assign((size_t) size, 0.0f);
        reset();
    }
    void reset() {
        for (auto& b : buf) std::fill(b.begin(), b.end(), 0.0f);
        for (auto& g : grains) g.on = false;
        write = 0; countdown = 0; scan = 0; lastL = lastR = 0;
    }

    // trigger: 1 = lanzar grano ahora (modo sincronizado), 0 = no, -1 = reloj libre
    void process(float inL, float inR, float& outL, float& outR, const GrainParams& p, int trigger) {
        if (!p.freeze) {
            const float fb = std::clamp(p.feedback, 0.0f, 0.92f);
            buf[0][(size_t) write] = std::tanh(inL + lastL * fb);
            buf[1][(size_t) write] = std::tanh(inR + lastR * fb);
        }
        // Estiramiento: el cabezal de lectura avanza a otra velocidad que la escritura
        scan += (p.freeze ? p.speed : p.speed - 1.0f);
        const double window = sr * 2.0;
        scan = std::fmod(scan, window);
        if (p.freeze ? false : std::abs(p.speed - 1.0f) < 0.001f) scan *= 0.999;

        if (trigger == 1) spawn(p);
        else if (trigger < 0 && --countdown <= 0) {
            spawn(p);
            const float jitter = 1.0f + p.humanize * (random() - 0.5f);
            countdown = std::max(1, (int) (sr / std::max(0.5f, p.density) * jitter));
        }

        float l = 0, r = 0;
        for (auto& g : grains) {
            if (!g.on) continue;
            const float env = window_((float) g.age / (float) g.len, p.shape);
            l += sample(0, g.read) * env * g.gl;
            r += sample(1, g.read) * env * g.gr;
            g.read += g.step;
            if (g.read >= size) g.read -= size;
            if (g.read < 0) g.read += size;
            if (++g.age >= g.len) g.on = false;
        }
        lastL = outL = l;
        lastR = outR = r;
        if (!p.freeze && ++write >= size) write = 0;
    }

    static float quantize(float semis, int scale) {
        static const int tables[6][13] = {
            {0}, {0,1,2,3,4,5,6,7,8,9,10,11,12}, {0,2,4,5,7,9,11,12}, {0,2,3,5,7,8,10,12}, {0,3,5,7,10,12}, {0,12} };
        static const int counts[6] = {0, 13, 8, 8, 6, 2};
        if (scale <= 0 || scale > 5) return semis;
        const float octave = std::floor(semis / 12.0f), rest = semis - octave * 12.0f;
        float best = 0;
        for (int i = 0; i < counts[scale]; ++i)
            if (std::abs(tables[scale][i] - rest) < std::abs(best - rest)) best = (float) tables[scale][i];
        return octave * 12.0f + best;
    }

    const Grain& grain(int i) const { return grains[i]; }

private:
    float random() {
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
        return (float) (seed & 0xffffff) / 16777216.0f;
    }
    static float window_(float x, float shape) {
        // shape 0 = campana suave, 1 = bordes cortos (más rítmico)
        const float edge = 0.5f - 0.45f * shape;
        const float d = std::min(x, 1.0f - x);
        if (d >= edge) return 1.0f;
        return 0.5f - 0.5f * std::cos(3.14159265f * d / edge);
    }
    float sample(int ch, double pos) const {
        const int i = (int) pos, j = (i + 1) % size;
        const float f = (float) (pos - i);
        return buf[ch][(size_t) i] + f * (buf[ch][(size_t) j] - buf[ch][(size_t) i]);
    }
    void spawn(const GrainParams& p) {
        for (auto& g : grains) {
            if (g.on) continue;
            const float semis = quantize(p.pitch + p.pitchRandom * (random() * 2.0f - 1.0f), p.scale);
            const double ratio = std::pow(2.0, semis / 12.0);
            const bool back = random() < p.reverse;
            g.len = std::max(32, (int) (p.sizeMs * 0.001 * sr * (1.0 + p.humanize * (random() - 0.5f) * 0.5)));
            double delay = (p.positionMs + p.sprayMs * random()) * 0.001 * sr - scan;
            // margen para que el grano nunca cruce el cabezal de escritura
            const double minDelay = back ? 4.0 : std::max(0.0, ratio - (p.freeze ? 0.0 : 1.0)) * g.len + 4.0;
            delay = std::clamp(delay, minDelay, (double) size - ratio * g.len - g.len - 4.0);
            g.read = write - delay;
            while (g.read < 0) g.read += size;
            g.step = back ? -ratio : ratio;
            g.pan = (random() * 2.0f - 1.0f) * p.width;
            const float overlap = p.density * p.sizeMs * 0.001f;
            const float gain = 1.0f / std::sqrt(std::max(1.0f, overlap * 0.6f));
            g.gl = gain * std::min(1.0f, 1.0f - g.pan);
            g.gr = gain * std::min(1.0f, 1.0f + g.pan);
            g.semis = (float) semis;
            g.age = 0; g.on = true;
            return;
        }
    }

    std::vector<float> buf[2];
    Grain grains[maxGrains];
    double sr = 44100, scan = 0;
    int size = 1, write = 0, countdown = 0;
    float lastL = 0, lastR = 0;
    uint32_t seed = 0x12345678;
};
