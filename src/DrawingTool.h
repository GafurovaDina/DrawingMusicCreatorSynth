#pragma once
#include "ofMain.h"
#include <vector>

// ─────────────────────────────────────────────
// Shared data structs used by all tools
// ─────────────────────────────────────────────
struct StrokePoint {
    ofVec2f pos;
    ofColor col;
    float   width = 2.0f;
};

struct Stroke {
    std::vector<StrokePoint> points;
};

struct Particle {
    ofVec2f pos;
    ofColor col;
    float   radius = 1.5f;
    float   life   = 1.0f;   // seconds remaining
};

// ─────────────────────────────────────────────
// Canvas state shared between tools (passed by ref)
// ─────────────────────────────────────────────
struct CanvasState {
    std::vector<Stroke>   strokes;     // committed strokes
    Stroke                activeStroke;// current in-progress stroke
    std::vector<Particle> particles;   // spray / permanent dots
    bool isDrawing = false;
};

// ─────────────────────────────────────────────
// Abstract base – OOP relationship #1: INHERITANCE
// ─────────────────────────────────────────────
class DrawingTool {
public:
    virtual ~DrawingTool() = default;

    // Called when tool becomes active or inactive
    virtual void onActivate()   {}
    virtual void onDeactivate() {}

    virtual void onMousePressed (int x, int y, int button, CanvasState& state) = 0;
    virtual void onMouseDragged (int x, int y, int button, CanvasState& state) = 0;
    virtual void onMouseReleased(int x, int y, int button, CanvasState& state) = 0;

    // Draw committed content owned by this tool
    virtual void draw(const CanvasState& state) const = 0;

    // Erase particles/strokes inside a circle (right-click eraser)
    virtual void eraseAtCircle(ofVec2f centre, float radius, CanvasState& state) {
        // Remove committed stroke points close to the circle
        for (auto& s : state.strokes) {
            s.points.erase(
                std::remove_if(s.points.begin(), s.points.end(),
                    [&](const StrokePoint& p) {
                        return p.pos.distance(centre) < radius;
                    }),
                s.points.end());
        }
    }

    const std::string& getName() const { return name; }

protected:
    ofColor colorFromMouse(int x, int y) const;
    std::string name = "Tool";
};

// ─────────────────────────────────────────────
// Pencil – solid 2-px line, no velocity effect
// ─────────────────────────────────────────────
class PencilTool : public DrawingTool {
public:
    PencilTool();
    void onMousePressed (int x, int y, int button, CanvasState& state) override;
    void onMouseDragged (int x, int y, int button, CanvasState& state) override;
    void onMouseReleased(int x, int y, int button, CanvasState& state) override;
    void draw           (const CanvasState& state) const override;
};

// ─────────────────────────────────────────────
// Brush – variable width based on mouse velocity
// ─────────────────────────────────────────────
class BrushTool : public DrawingTool {
public:
    BrushTool();
    void onActivate()   override;
    void onMousePressed (int x, int y, int button, CanvasState& state) override;
    void onMouseDragged (int x, int y, int button, CanvasState& state) override;
    void onMouseReleased(int x, int y, int button, CanvasState& state) override;
    void draw           (const CanvasState& state) const override;

    float maxWidth = 28.0f;   // scrollwheel adjustable

private:
    float     smoothedWidth = 6.0f;
    ofVec2f   lastPos;
    uint64_t  lastTimeMs  = 0;
};

// ─────────────────────────────────────────────
// Spray – randomised particles around cursor
// ─────────────────────────────────────────────
class SprayTool : public DrawingTool {
public:
    SprayTool();
    void onMousePressed (int x, int y, int button, CanvasState& state) override;
    void onMouseDragged (int x, int y, int button, CanvasState& state) override;
    void onMouseReleased(int x, int y, int button, CanvasState& state) override;
    void draw           (const CanvasState& state) const override;
    void eraseAtCircle  (ofVec2f centre, float radius, CanvasState& state) override;

    float sprayRadius   = 22.0f;   // scrollwheel adjustable
    int   particlesPerFrame = 35;

private:
    float particleLife  = 0.0f;    // 0 = permanent, >0 = fading
    void  sprayAt(int x, int y, CanvasState& state);
};
