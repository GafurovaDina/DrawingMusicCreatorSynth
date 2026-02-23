#include "SoundVisualizer.h"
#include <cmath>

void SoundVisualizer::pushAudioBlock(const std::vector<float>& block) {
    std::lock_guard<std::mutex> lk(bufMtx);
    // Keep a rolling buffer of the latest kBufSize samples
    for (float s : block) {
        if ((int)audioBuf.size() < kBufSize)
            audioBuf.push_back(s);
        else {
            // Shift left by one, push new sample
            std::rotate(audioBuf.begin(), audioBuf.begin()+1, audioBuf.end());
            audioBuf.back() = s;
        }
    }
}

void SoundVisualizer::draw(float x, float y, float w, float h,
                           float currentFreq, float currentAmp) const {
    if (!visible) return;

    std::vector<float> snap;
    {
        std::lock_guard<std::mutex> lk(bufMtx);
        snap = audioBuf;
    }
    if (snap.empty()) return;

    // ── Background panel ──────────────────────────────────────────────────
    ofSetColor(10, 10, 20, 190);
    ofDrawRectangle(x, y, w, h);

    float time = ofGetElapsedTimef();

    // ── Waveform ──────────────────────────────────────────────────────────
    int  n      = (int)snap.size();
    float midY  = y + h * 0.5f;
    float scaleY= h * 0.42f;

    // Colour cycles with frequency: map freq 20-2000 → hue 0-255
    float hue   = ofMap(currentFreq, 20.0f, 2000.0f, 160.0f, 255.0f, true);
    float pulseA= 180.0f + 70.0f * sinf(time * 4.0f);   // pulsing alpha

    ofSetColor(ofColor::fromHsb((unsigned char)hue, 200, 240, (unsigned char)pulseA));
    ofSetLineWidth(2.0f);

    ofBeginShape();
    for (int i = 0; i < n; ++i) {
        float px = x + (float)i / (float)(n-1) * w;
        float py = midY - snap[i] * scaleY;
        ofVertex(px, py);
    }
    ofEndShape(false);

    // ── Frequency bars ────────────────────────────────────────────────────
    // Simple "fake" bars: 16 bars whose height is driven by the waveform RMS
    // of that 1/16 slice, giving a nice moving EQ look.
    const int  kBars   = 16;
    float      barW    = w / (float)(kBars * 2.0f);  // half width + gap
    float      maxBarH = h * 0.85f;

    for (int b = 0; b < kBars; ++b) {
        int start = (b * n) / kBars;
        int end   = ((b+1) * n) / kBars;
        float rms = 0.0f;
        for (int i = start; i < end; ++i) rms += snap[i] * snap[i];
        rms = sqrtf(rms / (float)std::max(1, end-start));

        // Add a time-animated shimmer so bars are never dead when silent
        float shimmer = 0.01f * sinf(time * 6.0f + (float)b * 0.7f);
        float barH    = ofClamp((rms + shimmer) * maxBarH * 3.0f, 2.0f, maxBarH);

        float bx = x + (float)b * (barW * 2.0f) + barW * 0.5f;
        float by = y + h - barH;

        // Gradient: bottom = warm hue, top = cold blue
        float th  = ofMap((float)b, 0.0f, (float)kBars, hue, hue + 80.0f);
        ofSetColor(ofColor::fromHsb((unsigned char)fmodf(th, 255.0f), 220, 240, 200));
        ofDrawRectRounded(bx, by, barW, barH, 2.0f);
    }

    // ── Label ─────────────────────────────────────────────────────────────
    ofSetColor(200, 200, 220, 180);
    ofDrawBitmapString("AUDIO  " +
        ofToString((int)currentFreq) + " Hz  " +
        ofToString((int)(currentAmp * 1000.0f) / 10.0f) + "%",
        x + 6.0f, y + h - 6.0f);
}
