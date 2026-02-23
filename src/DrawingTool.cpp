#include "DrawingTool.h"
#include <algorithm>

// ─────────────────────────────────────────────
// DrawingTool – shared helpers
// ─────────────────────────────────────────────
ofColor DrawingTool::colorFromMouse(int x, int y) const {
    float hue   = ofMap((float)x, 0.0f, (float)ofGetWidth(),  0.0f, 255.0f, true);
    float alpha = ofMap((float)y, 0.0f, (float)ofGetHeight(), 255.0f, 50.0f, true);
    ofColor c   = ofColor::fromHsb((unsigned char)hue, 210, 225);
    c.a         = (unsigned char)alpha;
    return c;
}

// ─────────────────────────────────────────────
// PencilTool
// ─────────────────────────────────────────────
PencilTool::PencilTool() { name = "Pencil"; }

void PencilTool::onMousePressed(int x, int y, int /*button*/, CanvasState& state) {
    state.activeStroke.points.clear();
    StrokePoint sp;
    sp.pos   = { (float)x, (float)y };
    sp.col   = colorFromMouse(x, y);
    sp.width = 2.0f;
    state.activeStroke.points.push_back(sp);
}

void PencilTool::onMouseDragged(int x, int y, int /*button*/, CanvasState& state) {
    StrokePoint sp;
    sp.pos   = { (float)x, (float)y };
    sp.col   = colorFromMouse(x, y);
    sp.width = 2.0f;
    state.activeStroke.points.push_back(sp);
}

void PencilTool::onMouseReleased(int x, int y, int /*button*/, CanvasState& state) {
    if (state.activeStroke.points.size() > 1)
        state.strokes.push_back(state.activeStroke);
    state.activeStroke.points.clear();
}

void PencilTool::draw(const CanvasState& state) const {
    // Committed strokes
    for (const auto& s : state.strokes) {
        for (size_t i = 1; i < s.points.size(); ++i) {
            const auto& a = s.points[i-1];
            const auto& b = s.points[i];
            ofSetLineWidth(a.width);
            ofSetColor(a.col);
            ofDrawLine(a.pos, b.pos);
        }
    }
    // Active stroke
    for (size_t i = 1; i < state.activeStroke.points.size(); ++i) {
        const auto& a = state.activeStroke.points[i-1];
        const auto& b = state.activeStroke.points[i];
        ofSetLineWidth(a.width);
        ofSetColor(a.col);
        ofDrawLine(a.pos, b.pos);
    }
}

// ─────────────────────────────────────────────
// BrushTool
// ─────────────────────────────────────────────
BrushTool::BrushTool() { name = "Brush"; }

void BrushTool::onActivate() {
    smoothedWidth = 6.0f;
}

void BrushTool::onMousePressed(int x, int y, int /*button*/, CanvasState& state) {
    smoothedWidth = 6.0f;
    lastPos.set((float)x, (float)y);
    lastTimeMs = ofGetElapsedTimeMillis();

    state.activeStroke.points.clear();
    StrokePoint sp;
    sp.pos   = lastPos;
    sp.col   = colorFromMouse(x, y);
    sp.width = smoothedWidth;
    state.activeStroke.points.push_back(sp);
}

void BrushTool::onMouseDragged(int x, int y, int /*button*/, CanvasState& state) {
    uint64_t nowMs = ofGetElapsedTimeMillis();
    float dt       = std::max(1.0f, (float)(nowMs - lastTimeMs)) / 1000.0f;
    ofVec2f cur((float)x, (float)y);
    float dist     = cur.distance(lastPos);
    float speed    = dist / dt;

    // Fast = thick, slow = thin  (inverted from typical brush – feels more like pressure)
    float targetW  = ofMap(speed, 0.0f, 3000.0f, 2.0f, maxWidth, true);
    smoothedWidth  = ofLerp(smoothedWidth, targetW, 0.2f);

    StrokePoint sp;
    sp.pos   = cur;
    sp.col   = colorFromMouse(x, y);
    sp.width = smoothedWidth;
    state.activeStroke.points.push_back(sp);

    lastPos    = cur;
    lastTimeMs = nowMs;
}

void BrushTool::onMouseReleased(int x, int y, int /*button*/, CanvasState& state) {
    if (state.activeStroke.points.size() > 1)
        state.strokes.push_back(state.activeStroke);
    state.activeStroke.points.clear();
}

void BrushTool::draw(const CanvasState& state) const {
    for (const auto& s : state.strokes) {
        for (size_t i = 1; i < s.points.size(); ++i) {
            const auto& a = s.points[i-1];
            const auto& b = s.points[i];
            ofSetLineWidth(a.width);
            ofSetColor(a.col);
            ofDrawLine(a.pos, b.pos);
        }
    }
    for (size_t i = 1; i < state.activeStroke.points.size(); ++i) {
        const auto& a = state.activeStroke.points[i-1];
        const auto& b = state.activeStroke.points[i];
        ofSetLineWidth(a.width);
        ofSetColor(a.col);
        ofDrawLine(a.pos, b.pos);
    }
}

// ─────────────────────────────────────────────
// SprayTool
// ─────────────────────────────────────────────
SprayTool::SprayTool() { name = "Spray"; }

void SprayTool::sprayAt(int x, int y, CanvasState& state) {
    ofColor col = colorFromMouse(x, y);
    for (int i = 0; i < particlesPerFrame; ++i) {
        float angle  = ofRandom(TWO_PI);
        // More particles near centre (bell-like distribution)
        float r      = ofRandom(sprayRadius) * ofRandom(1.0f);
        Particle p;
        p.pos    = ofVec2f((float)x, (float)y) + ofVec2f(cos(angle)*r, sin(angle)*r);
        p.col    = col;
        p.life   = 0.0f;  // permanent
        p.radius = ofRandom(1.0f, 3.0f);
        state.particles.push_back(p);
    }
}

void SprayTool::onMousePressed(int x, int y, int /*button*/, CanvasState& state) {
    sprayAt(x, y, state);
}

void SprayTool::onMouseDragged(int x, int y, int /*button*/, CanvasState& state) {
    sprayAt(x, y, state);
}

void SprayTool::onMouseReleased(int /*x*/, int /*y*/, int /*button*/, CanvasState& /*state*/) {
    // nothing to commit — particles already added
}

void SprayTool::draw(const CanvasState& state) const {
    for (const auto& p : state.particles) {
        ofSetColor(p.col);
        ofDrawCircle(p.pos, p.radius);
    }
}

void SprayTool::eraseAtCircle(ofVec2f centre, float radius, CanvasState& state) {
    // Remove particles inside the eraser circle
    state.particles.erase(
        std::remove_if(state.particles.begin(), state.particles.end(),
            [&](const Particle& p) {
                return p.pos.distance(centre) < radius;
            }),
        state.particles.end());
    // Also erase stroke points
    DrawingTool::eraseAtCircle(centre, radius, state);
}
