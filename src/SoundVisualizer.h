#pragma once
#include "ofMain.h"
#include <vector>
#include <mutex>

// ─────────────────────────────────────────────
// SoundVisualizer – composed inside ofApp (HAS-A)
// Reads a snapshot of the audio buffer and draws
// an animated waveform + frequency bars.
// ─────────────────────────────────────────────
class SoundVisualizer {
public:
    SoundVisualizer() = default;

    // Called from audioOut() – thread-safe snapshot
    void pushAudioBlock(const std::vector<float>& block);

    // Called from draw() – renders visualizer at given rect
    void draw(float x, float y, float w, float h,
              float currentFreq, float currentAmp) const;

    bool visible = true;

private:
    mutable std::mutex  bufMtx;
    std::vector<float>  audioBuf;   // latest snapshot (up to kBufSize samples)
    static constexpr int kBufSize = 512;
};
