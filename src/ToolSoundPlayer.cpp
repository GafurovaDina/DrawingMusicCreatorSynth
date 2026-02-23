#include "ToolSoundPlayer.h"

void ToolSoundPlayer::loadSounds(const std::string& pencilFile,
                                  const std::string& brushFile,
                                  const std::string& sprayFile) {
    struct Entry { DrawingCanvas::ToolType type; const std::string& file; };
    Entry entries[] = {
        { DrawingCanvas::ToolType::Pencil, pencilFile },
        { DrawingCanvas::ToolType::Brush,  brushFile  },
        { DrawingCanvas::ToolType::Spray,  sprayFile  },
    };
    for (auto& e : entries) {
        if (e.file.empty()) continue;
        int k = key(e.type);
        if (players[k].load(e.file)) {
            players[k].setLoop(true);
            players[k].setVolume(0.75f);
        } else {
            ofLogWarning("ToolSoundPlayer") << "Could not load: " << e.file;
            players.erase(k);
        }
    }
}

void ToolSoundPlayer::playForTool(DrawingCanvas::ToolType t) {
    int k = key(t);
    if (k == currentKey) return;  // already playing

    // Stop previous
    if (currentKey != -1) {
        auto it = players.find(currentKey);
        if (it != players.end()) it->second.stop();
    }

    // Start new
    currentKey = k;
    auto it = players.find(k);
    if (it != players.end()) {
        it->second.setPosition(0.0f);
        it->second.play();
    }
}

void ToolSoundPlayer::stopAll() {
    for (auto& [k, p] : players) p.stop();
    currentKey = -1;
}
