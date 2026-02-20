#pragma once

#include "ofMain.h"

class ofApp : public ofBaseApp{

	public:
		void setup() override;
		void update() override;
		void draw() override;
	

		void keyPressed(int key) override;
		void mouseDragged(int x, int y, int button) override;
		void mousePressed(int x, int y, int button) override;
		void mouseReleased(int x, int y, int button) override;
		void exit() override;

	void audioOut(ofSoundBuffer& buffer) override;
	
	ofSoundStream soundStream;
	int sampleRate = 48000;
	int bufferSize = 512;
	
	float phase = 0.0f;
	
	float currentFreq = 220.0f;
	float targetFreq = 220.0f;
	
	float currentAmp = 0.0f;
	float targetAmp = 0.0f;
	
	float currentCutoff = 1000.0f;
	float targetCutoff = 1000.0f;
	
	float lpOut = 0.0f;
	
	float xNorm = 0.5f;
	float yNorm = 0.5f;
	float speedNorm = 0.0f;
	
	bool audioGate = false;

	
private:
	enum class ToolType{Pen, Brush, Spray};
	ToolType currentTool = ToolType::Pen;
	
	ofColor colorFromMouse(int x, int y) const;
	
	struct StrokePoint{
		ofVec2f pos;
		ofColor col;
		float width = 2.0f;
	};
	
	struct Stroke{
		std::vector<StrokePoint> points;
	};
	
	std::vector<Stroke> penStrokes;
	std::vector<Stroke> brushStrokes;
	Stroke activeStroke;
	bool isDrawing = false;
	
	ofVec2f LastMousePos;
	uint64_t lastTimeMs = 0;
	float smoothedWidth = 6.0f;
	
	struct Particle{
		ofVec2f pos;
		ofColor col;
		float radius = 1.5f;
		float life = 1.0f;
	};
	
	std::vector<Particle> particles;
	
	int sprayParticlesPerFrame = 30;
	float sprayRadius = 18.0f;
	float sprayParticleLife = 0.6f;
};

