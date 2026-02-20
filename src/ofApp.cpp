#include "ofApp.h"

//--------------------------------------------------------------
void ofApp::setup(){
	ofBackground(255);
		ofSetFrameRate(60);
		ofEnableAlphaBlending();

		LastMousePos.set(0, 0);
		lastTimeMs = ofGetElapsedTimeMillis();
	ofSoundStreamSettings settings;
	
	settings.setOutListener(this);
	settings.sampleRate = sampleRate;
	settings.numOutputChannels = 2;
	settings.numInputChannels = 0;
	settings.bufferSize = bufferSize;
	
	soundStream.setup(settings);
}

void ofApp::exit(){
	soundStream.stop();
	soundStream.close();
}
//--------------------------------------------------------------
void ofApp::update(){
}
//--------------------------------------------------------------
void ofApp::draw(){
	ofSetColor(0);
	   std::string toolName =
		   (currentTool == ToolType::Pen) ? "Pen (1)" :
		   (currentTool == ToolType::Brush) ? "Brush (2)" :
		   "Spray (3)";
	   ofDrawBitmapString("Tool: " + toolName + " | C = clear", 20, 30);
	   ofDrawBitmapString("Hue: mouseX | Opacity: mouseY", 20, 50);
	for (const auto &s : penStrokes) {
			for (size_t i = 1; i < s.points.size(); ++i) {
				const auto &a = s.points[i - 1];
				const auto &b = s.points[i];
				ofSetLineWidth(a.width);
				ofSetColor(a.col);
				ofDrawLine(a.pos, b.pos);
			}
}
	for (const auto &s : brushStrokes) {
			for (size_t i = 1; i < s.points.size(); ++i) {
				const auto &a = s.points[i - 1];
				const auto &b = s.points[i];
				ofSetLineWidth(a.width);
				ofSetColor(a.col);
				ofDrawLine(a.pos, b.pos);
			}
		}
	if (isDrawing && (currentTool == ToolType::Pen || currentTool == ToolType::Brush)) {
		   const auto &s = activeStroke;
		   for (size_t i = 1; i < s.points.size(); ++i) {
			   const auto &a = s.points[i - 1];
			   const auto &b = s.points[i];
			   ofSetLineWidth(a.width);
			   ofSetColor(a.col);
			   ofDrawLine(a.pos, b.pos);
		   }
	   }
	for (const auto &p : particles) {
		   ofColor c = p.col;
		   float life01 = ofClamp(p.life / sprayParticleLife, 0.0f, 1.0f);
		   c.a = static_cast<unsigned char>(c.a * life01);

		   ofSetColor(c);
		   ofDrawCircle(p.pos, p.radius);
	   }
	ofSetLineWidth(1.0f);
  }
void ofApp::keyPressed(int key) {
	if (key == '1') currentTool = ToolType::Pen;
	if (key == '2') currentTool = ToolType::Brush;
	if (key == '3') currentTool = ToolType::Spray;

	if (key == 'c' || key == 'C') {
		penStrokes.clear();
		brushStrokes.clear();
		particles.clear();
		activeStroke.points.clear();
		isDrawing = false;
	}
}

void ofApp::mousePressed(int x, int y, int button) {
	audioGate = true;
	
	xNorm = ofClamp((float)x/(float)ofGetWidth(),0.0f, 1.0f);
	yNorm = ofClamp((float)y/(float)ofGetHeight(),0.0f, 1.0f);
	
	targetAmp = 0.05f;
	
	isDrawing = true;
	activeStroke.points.clear();

	LastMousePos.set(x, y);
	lastTimeMs = ofGetElapsedTimeMillis();
	
	smoothedWidth = 6.0f;

		if (currentTool == ToolType::Pen) {
			StrokePoint sp;
			sp.pos = { (float)x, (float)y };
			sp.col = colorFromMouse(x, y);
			sp.width = 2.0f;
			activeStroke.points.push_back(sp);
		} else if (currentTool == ToolType::Brush) {
			StrokePoint sp;
			sp.pos = { (float)x, (float)y };
			sp.col = colorFromMouse(x, y);
			sp.width = smoothedWidth;
			activeStroke.points.push_back(sp);
		} else if (currentTool == ToolType::Spray) {
			mouseDragged(x, y, button);
		}
	}

void ofApp::mouseDragged(int x, int y, int button) {
	xNorm = ofClamp((float)x/(float)ofGetWidth(), 0.0f, 1.0f);
	yNorm = ofClamp((float)y / (float)ofGetHeight(), 0.0f, 1.0f);
	float dx = (float)(x - ofGetPreviousMouseX());
	float dy = (float)(y - ofGetPreviousMouseY());
	float speed = sqrtf(dx*dx + dy*dy);
	
	const float maxSpeed = 60.0f;
	speedNorm = ofClamp(speed / maxSpeed, 0.0f, 1.0f);
	
	targetFreq = ofMap(xNorm, 0.0f, 1.0f, 20.0f, 2000.0f, true);
	targetCutoff = ofMap(yNorm, 0.0f, 1.0f, 8000.0f, 200.0f, true);
	targetAmp = ofMap(speedNorm, 0.0f, 1.0f, 0.02f, 0.20f, true);
	audioGate = true;
	
	if (!isDrawing) return;

	if (currentTool == ToolType::Pen) {
		StrokePoint sp;
		sp.pos = { (float)x, (float)y };
		sp.col = colorFromMouse(x, y);
		sp.width = 2.0f;
		activeStroke.points.push_back(sp);
	}
	else if (currentTool == ToolType::Brush) {
		const uint64_t nowMs = ofGetElapsedTimeMillis();
		const float dt = std::max(1.0f, (float)(nowMs - lastTimeMs)) / 1000.0f;
		const ofVec2f cur((float)x, (float)y);
		const float dist = cur.distance(LastMousePos);
		const float speed = dist / dt;
		
		float targetWidth = ofMap(speed, 0.0f, 2000.0f, 3.0f, 18.0f, true);

		smoothedWidth = ofLerp(smoothedWidth, targetWidth, 0.25f);

			   StrokePoint sp;
			   sp.pos = cur;
			   sp.col = colorFromMouse(x, y);
			   sp.width = smoothedWidth;
			   activeStroke.points.push_back(sp);

			   LastMousePos = cur;
			   lastTimeMs = nowMs;
		   }
	else if (currentTool == ToolType::Spray) {
		   
		   ofColor col = colorFromMouse(x, y);

		   for (int i = 0; i < sprayParticlesPerFrame; ++i) {
			   float angle = ofRandom(TWO_PI);
			   float r = ofRandom(sprayRadius);
			   ofVec2f offset(std::cos(angle) * r, std::sin(angle) * r);

			   Particle p;
			   p.pos = ofVec2f((float)x, (float)y) + offset;
			   p.col = col;
			   p.life = sprayParticleLife;
			   p.radius = ofRandom(1.0f, 2.5f);

			   particles.push_back(p);
		   }
	   }
   }
void ofApp::mouseReleased(int x, int y, int button) {
	if (!isDrawing) return;
	isDrawing = false;

	if (currentTool == ToolType::Pen) {
		if (activeStroke.points.size() > 1) penStrokes.push_back(activeStroke);
	} else if (currentTool == ToolType::Brush) {
		if (activeStroke.points.size() > 1) brushStrokes.push_back(activeStroke);
	}

	activeStroke.points.clear();
	
	targetAmp = 0.0f;
	audioGate = false;
}

ofColor ofApp::colorFromMouse(int x, int y) const {
	
	float hue = ofMap((float)x, 0.0f, (float)ofGetWidth(), 0.0f, 255.0f, true);


	float alpha = ofMap((float)y, 0.0f, (float)ofGetHeight(), 255.0f, 40.0f, true);


	unsigned char sat = 200;
	unsigned char bri = 230;

	ofColor c = ofColor::fromHsb((unsigned char)hue, sat, bri);
	c.a = (unsigned char)alpha;
	return c;
}

void ofApp::audioOut(ofSoundBuffer & buffer) {
	
	
	
	
	
	
	const int nFrames = (int)buffer.getNumFrames();
		const int nCh = buffer.getNumChannels();
	
	const float freqSmooth = 0.0025f;
		const float ampSmooth  = 0.0050f;
	const float cutSmooth  = 0.0025f;
	
	for (int i = 0; i < nFrames; i++) {
		currentFreq   += (targetFreq   - currentFreq)   * freqSmooth;
		currentAmp    += (targetAmp    - currentAmp)    * ampSmooth;
		currentCutoff += (targetCutoff - currentCutoff) * cutSmooth;
		
		if (!audioGate && currentAmp < 0.0001f) {
			for (int ch = 0; ch < nCh; ch++) {
				buffer[i * nCh + ch] = 0.0f;
			}
			continue;
		}
		
		float phaseInc = TWO_PI * currentFreq / (float)sampleRate;
		phase += phaseInc;
		if (phase > TWO_PI) phase -= TWO_PI;
		
		float osc = sinf(phase);
		//if (oscType == OscType::Sine) {
		//osc = sinf(phase);
		//} else {
		//	osc = (phase / TWO_PI) * 2.0f - 1.0f;
		//}
		
		float raw = osc * currentAmp;
		float a = expf(-2.0f * PI * currentCutoff / (float)sampleRate);
			   lpOut = (1.0f - a) * raw + a * lpOut;

			
			   for (int ch = 0; ch < nCh; ch++) {
				   buffer[i * nCh + ch] = lpOut;
			   }
		   }
	   }
