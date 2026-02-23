#include "DrawingCanvas.h"

// Helper to cast ToolType to int for map key
static int key(DrawingCanvas::ToolType t) { return static_cast<int>(t); }

DrawingCanvas::DrawingCanvas() {
    tools[key(ToolType::Pencil)] = std::make_unique<PencilTool>();
    tools[key(ToolType::Brush)]  = std::make_unique<BrushTool>();
    tools[key(ToolType::Spray)]  = std::make_unique<SprayTool>();
}

void DrawingCanvas::setup() {
    activeToolType = ToolType::Pencil;
}

CanvasState& DrawingCanvas::stateFor(ToolType t) {
    return toolStates[key(t)];
}

DrawingTool* DrawingCanvas::getActiveToolPtr() const {
    auto it = tools.find(key(activeToolType));
    return (it != tools.end()) ? it->second.get() : nullptr;
}

std::string DrawingCanvas::getActiveToolName() const {
    auto* t = getActiveToolPtr();
    return t ? t->getName() : "?";
}

void DrawingCanvas::setTool(ToolType t) {
    if (auto* prev = getActiveToolPtr()) prev->onDeactivate();
    activeToolType = t;
    if (auto* next = getActiveToolPtr()) next->onActivate();
}

void DrawingCanvas::draw() const {
    // Draw ALL tools' committed content so switching doesn't erase art
    for (auto& [k, tool] : tools) {
        auto stateIt = toolStates.find(k);
        if (stateIt != toolStates.end()) {
            tool->draw(stateIt->second);
        }
    }
    // Draw the active tool's live stroke on top
    auto* activeTool = getActiveToolPtr();
    if (activeTool) {
        auto stateIt = toolStates.find(key(activeToolType));
        if (stateIt != toolStates.end()) {
            // Active stroke already drawn inside tool->draw(), so skip duplicate
            // (draw() already renders activeStroke)
        }
    }
    ofSetLineWidth(1.0f);
}

void DrawingCanvas::clear() {
    for (auto& [k, s] : toolStates) {
        s.strokes.clear();
        s.activeStroke.points.clear();
        s.particles.clear();
        s.isDrawing = false;
    }
}

void DrawingCanvas::onMousePressed(int x, int y, int button) {
    if (button == OF_MOUSE_BUTTON_RIGHT) {
        eraseAt(x, y);
        return;
    }
    auto& state = stateFor(activeToolType);
    state.isDrawing = true;
    if (auto* t = getActiveToolPtr()) t->onMousePressed(x, y, button, state);
}

void DrawingCanvas::onMouseDragged(int x, int y, int button) {
    if (button == OF_MOUSE_BUTTON_RIGHT) {
        eraseAt(x, y);
        return;
    }
    auto& state = stateFor(activeToolType);
    if (!state.isDrawing) return;
    if (auto* t = getActiveToolPtr()) t->onMouseDragged(x, y, button, state);
}

void DrawingCanvas::onMouseReleased(int x, int y, int button) {
    if (button == OF_MOUSE_BUTTON_RIGHT) return;
    auto& state = stateFor(activeToolType);
    if (!state.isDrawing) return;
    state.isDrawing = false;
    if (auto* t = getActiveToolPtr()) t->onMouseReleased(x, y, button, state);
}

void DrawingCanvas::onScrollWheel(float delta) {
    auto* t = getActiveToolPtr();
    if (!t) return;
    if (auto* b = dynamic_cast<BrushTool*>(t)) {
        b->maxWidth = ofClamp(b->maxWidth + delta * 2.0f, 4.0f, 60.0f);
    } else if (auto* s = dynamic_cast<SprayTool*>(t)) {
        s->sprayRadius = ofClamp(s->sprayRadius + delta * 2.0f, 5.0f, 80.0f);
    }
}

void DrawingCanvas::eraseAt(int x, int y) {
    ofVec2f centre((float)x, (float)y);
    // Erase across ALL tool states so right-click erases anything visible
    for (auto& [k, tool] : tools) {
        auto it = toolStates.find(k);
        if (it != toolStates.end()) {
            tool->eraseAtCircle(centre, eraserRadius, it->second);
        }
    }
}
