#pragma once
#include "ofMain.h"
#include "DrawingCanvas.h"
#include "SoundVisualizer.h"
#include "ToolSoundPlayer.h"

// ─────────────────────────────────────────────────────────────────────────────
// ofApp
// OOP: COMPOSITION – ofApp HAS-A DrawingCanvas, SoundVisualizer, ToolSoundPlayer
// ─────────────────────────────────────────────────────────────────────────────
class ofApp : public ofBaseApp {
public:
    // Core lifecycle
    void setup()  override;
    void update() override;
    void draw()   override;
    void exit()   override;

    // Input events
    void keyPressed      (int key) override;
    void mousePressed    (int x, int y, int button) override;
    void mouseDragged    (int x, int y, int button) override;
    void mouseReleased   (int x, int y, int button) override;
    void mouseScrolled   (int x, int y, float scrollX, float scrollY) override;

    // Audio callback
    void audioOut(ofSoundBuffer& buffer) override;

    // ── Composed objects ──────────────────────────────────────────────────
    DrawingCanvas   canvas;
    SoundVisualizer visualizer;
    ToolSoundPlayer toolSounds;

    // ── Audio engine ──────────────────────────────────────────────────────
    ofSoundStream soundStream;
    int sampleRate  = 48000;
    int bufferSize  = 512;

    float phase        = 0.0f;
    float currentFreq  = 220.0f;  float targetFreq  = 220.0f;
    float currentAmp   = 0.0f;    float targetAmp   = 0.0f;
    float currentCutoff= 1000.0f; float targetCutoff= 1000.0f;
    float lpOut        = 0.0f;

    float xNorm    = 0.5f;
    float yNorm    = 0.5f;
    float speedNorm= 0.0f;
    bool  audioGate= false;

private:
    void drawUI() const;
    void drawEraserCursor() const;

    bool  showHelp    = true;
    float eraserAlpha = 0.0f;
    bool  rightHeld   = false;
};
