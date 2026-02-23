#pragma once
#include "ofMain.h"
#include "DrawingTool.h"
#include <unordered_map>
#include <memory>

// ─────────────────────────────────────────────
// DrawingCanvas – OOP relationship #2: COMPOSITION
// ofApp HAS-A DrawingCanvas; DrawingCanvas HAS-A collection of DrawingTool*
// ─────────────────────────────────────────────
class DrawingCanvas {
public:
    enum class ToolType { Pencil, Brush, Spray };

    DrawingCanvas();

    void setup();
    void draw() const;
    void clear();

    // Tool management
    ToolType    getActiveTool() const { return activeToolType; }
    DrawingTool* getActiveToolPtr() const;
    std::string  getActiveToolName() const;
    void         setTool(ToolType t);

    // Mouse events delegated from ofApp
    void onMousePressed (int x, int y, int button);
    void onMouseDragged (int x, int y, int button);
    void onMouseReleased(int x, int y, int button);

    // Scroll-wheel: adjust tool parameter
    void onScrollWheel(float delta);

    // Right-click erase
    void eraseAt(int x, int y);
    float eraserRadius = 30.0f;

private:
    CanvasState canvasState;
    ToolType    activeToolType = ToolType::Pencil;

    // Each tool owns its own committed strokes/particles via CanvasState,
    // but we keep one CanvasState per tool so strokes don't mix.
    std::unordered_map<int, CanvasState>                  toolStates;
    std::unordered_map<int, std::unique_ptr<DrawingTool>> tools;

    CanvasState& stateFor(ToolType t);
};
