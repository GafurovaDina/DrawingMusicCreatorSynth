#include "ofApp.h"
#include <cmath>

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::setup() {
    ofSetWindowTitle("MySynthesizer - Draw & Sound");
    ofBackground(255);
    ofSetFrameRate(60);
    ofEnableAlphaBlending();

    // ── Canvas ────────────────────────────────────────────────────────────
    canvas.setup();

    // ── Tool sounds (looping samples) ─────────────────────────────────────
    toolSounds.loadSounds("pencil.wav", "brush.wav", "spray.wav");
    toolSounds.playForTool(canvas.getActiveTool());

    // ── Audio stream ──────────────────────────────────────────────────────
    ofSoundStreamSettings ss;
    ss.setOutListener(this);
    ss.sampleRate         = sampleRate;
    ss.numOutputChannels  = 2;
    ss.numInputChannels   = 0;
    ss.bufferSize         = bufferSize;
    soundStream.setup(ss);
}

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::exit() {
    toolSounds.stopAll();
    soundStream.stop();
    soundStream.close();
}

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::update() {
    // Fade eraser cursor alpha
    float targetAlpha = rightHeld ? 200.0f : 0.0f;
    eraserAlpha       = ofLerp(eraserAlpha, targetAlpha, 0.25f);
}

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::draw() {
    // White canvas background
    ofSetColor(255);
    ofDrawRectangle(0, 0, ofGetWidth(), ofGetHeight());

    // ── All drawing content ───────────────────────────────────────────────
    canvas.draw();

    // ── Sound visualizer (bottom strip) ──────────────────────────────────
    float vizH = 90.0f;
    float vizY = (float)ofGetHeight() - vizH;
    visualizer.draw(0.0f, vizY, (float)ofGetWidth(), vizH, currentFreq, currentAmp);

    // ── HUD / UI ──────────────────────────────────────────────────────────
    drawUI();

    // ── Eraser cursor ─────────────────────────────────────────────────────
    if (eraserAlpha > 4.0f) drawEraserCursor();
}

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::drawUI() const {
    // Dark translucent top bar
    ofSetColor(15, 15, 25, 185);
    ofDrawRectangle(0, 0, (float)ofGetWidth(), 62.0f);

    using TT        = DrawingCanvas::ToolType;
    TT t            = canvas.getActiveTool();
    std::string tn  = canvas.getActiveToolName();

    // Tool buttons: highlight active
    float btnX = 20.0f;
    struct BtnInfo { std::string label; TT type; };
    BtnInfo btns[] = {{"[1] Pencil", TT::Pencil},
                      {"[2] Brush",  TT::Brush },
                      {"[3] Spray",  TT::Spray }};
    for (auto& b : btns) {
        bool active = (t == b.type);
        ofSetColor(active ? ofColor(80,200,120) : ofColor(120));
        ofDrawBitmapString(b.label, btnX, 22);
        btnX += 120.0f;
    }

    // Scroll info
    ofSetColor(160, 160, 200);
    ofDrawBitmapString("Scroll = adjust size  |  Right-drag = erase  |  C = clear  |  H = help", 20.0f, 42.0f);

    if (showHelp) {
        ofSetColor(200, 200, 220, 210);
        ofDrawBitmapString(
            "X-axis -> Hue & Pitch  |  Y-axis -> Opacity & Filter  |  Speed -> Brush width & Volume",
            20.0f, 58.0f);
    }
}

void ofApp::drawEraserCursor() const {
    int mx = ofGetMouseX();
    int my = ofGetMouseY();
    ofSetColor(255, 80, 80, (int)eraserAlpha);
    ofNoFill();
    ofSetLineWidth(2.0f);
    ofDrawCircle(mx, my, canvas.eraserRadius);
    ofFill();
    ofSetLineWidth(1.0f);
}

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::keyPressed(int key) {
    using TT = DrawingCanvas::ToolType;

    if (key == '1') { canvas.setTool(TT::Pencil); toolSounds.playForTool(TT::Pencil); }
    if (key == '2') { canvas.setTool(TT::Brush);  toolSounds.playForTool(TT::Brush);  }
    if (key == '3') { canvas.setTool(TT::Spray);  toolSounds.playForTool(TT::Spray);  }

    if (key == 'c' || key == 'C') canvas.clear();
    if (key == 'h' || key == 'H') showHelp = !showHelp;
    if (key == 'v' || key == 'V') visualizer.visible = !visualizer.visible;
}

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::mousePressed(int x, int y, int button) {
    if (button == OF_MOUSE_BUTTON_RIGHT) {
        rightHeld = true;
    } else {
        audioGate  = true;
        targetAmp  = 0.05f;
        xNorm      = ofClamp((float)x / ofGetWidth(),  0.0f, 1.0f);
        yNorm      = ofClamp((float)y / ofGetHeight(), 0.0f, 1.0f);
        targetFreq = ofMap(xNorm, 0.0f, 1.0f, 20.0f, 2000.0f, true);
        targetCutoff = ofMap(yNorm, 0.0f, 1.0f, 8000.0f, 200.0f, true);
    }
    canvas.onMousePressed(x, y, button);
}

void ofApp::mouseDragged(int x, int y, int button) {
    if (button == OF_MOUSE_BUTTON_RIGHT) {
        rightHeld = true;
    } else {
        xNorm = ofClamp((float)x / ofGetWidth(),  0.0f, 1.0f);
        yNorm = ofClamp((float)y / ofGetHeight(), 0.0f, 1.0f);

        float dx    = (float)(x - ofGetPreviousMouseX());
        float dy    = (float)(y - ofGetPreviousMouseY());
        float speed = sqrtf(dx*dx + dy*dy);

        const float maxSpeed = 60.0f;
        speedNorm = ofClamp(speed / maxSpeed, 0.0f, 1.0f);

        targetFreq   = ofMap(xNorm, 0.0f, 1.0f, 20.0f,   2000.0f, true);
        targetCutoff = ofMap(yNorm, 0.0f, 1.0f, 8000.0f,  200.0f, true);
        targetAmp    = ofMap(speedNorm, 0.0f, 1.0f, 0.02f, 0.20f,  true);
        audioGate    = true;
    }
    canvas.onMouseDragged(x, y, button);
}

void ofApp::mouseReleased(int x, int y, int button) {
    if (button == OF_MOUSE_BUTTON_RIGHT) {
        rightHeld = false;
    } else {
        targetAmp  = 0.0f;
        audioGate  = false;
    }
    canvas.onMouseReleased(x, y, button);
}

void ofApp::mouseScrolled(int /*x*/, int /*y*/, float /*scrollX*/, float scrollY) {
    canvas.onScrollWheel(scrollY);
}

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::audioOut(ofSoundBuffer& buffer) {
    const int nFrames = (int)buffer.getNumFrames();
    const int nCh     = buffer.getNumChannels();

    const float freqSmooth = 0.002f;
    const float ampSmooth  = 0.005f;
    const float cutSmooth  = 0.002f;

    std::vector<float> mono(nFrames);

    for (int i = 0; i < nFrames; ++i) {
        currentFreq   += (targetFreq   - currentFreq)   * freqSmooth;
        currentAmp    += (targetAmp    - currentAmp)    * ampSmooth;
        currentCutoff += (targetCutoff - currentCutoff) * cutSmooth;

        if (!audioGate && currentAmp < 0.0001f) {
            for (int ch = 0; ch < nCh; ++ch)
                buffer[i * nCh + ch] = 0.0f;
            mono[i] = 0.0f;
            continue;
        }

        float phaseInc = TWO_PI * currentFreq / (float)sampleRate;
        phase += phaseInc;
        if (phase > TWO_PI) phase -= TWO_PI;

        // Sine oscillator
        float osc = sinf(phase);
        float raw = osc * currentAmp;

        // 1-pole low-pass filter (simulates brightness from Y-axis)
        float a  = expf(-TWO_PI * currentCutoff / (float)sampleRate);
        lpOut    = (1.0f - a) * raw + a * lpOut;

        mono[i] = lpOut;
        for (int ch = 0; ch < nCh; ++ch)
            buffer[i * nCh + ch] = lpOut;
    }

    // Feed visualizer
    visualizer.pushAudioBlock(mono);
}