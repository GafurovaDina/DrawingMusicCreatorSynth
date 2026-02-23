#pragma once
#include "ofMain.h"
#include "DrawingCanvas.h"
#include <unordered_map>

// ─────────────────────────────────────────────
// ToolSoundPlayer – HAS-A ofSoundPlayer per tool
// Plays a looping sample whenever a tool is selected.
// ─────────────────────────────────────────────
class ToolSoundPlayer {
public:
    ToolSoundPlayer() = default;

    // Load wav files for each tool. Pass empty string to skip.
    void loadSounds(const std::string& pencilFile,
                    const std::string& brushFile,
                    const std::string& sprayFile);

    // Stop current loop, start the one for tool t
    void playForTool(DrawingCanvas::ToolType t);

    // Stop all playback
    void stopAll();

private:
    std::unordered_map<int, ofSoundPlayer> players;
    int currentKey = -1;

    static int key(DrawingCanvas::ToolType t) { return static_cast<int>(t); }
};
