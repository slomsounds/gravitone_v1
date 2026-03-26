#include "ofApp.h"

void ofApp::setup() {
	ofSetFrameRate(60);
	ofSetCircleResolution(80);
	ofSetBackgroundAuto(false);
	ofBackground(200);

	// Audio output
	ofSoundStreamSettings settings;
	settings.setOutListener(this);
	settings.sampleRate = sampleRate;
	settings.numOutputChannels = 2;
	settings.bufferSize = 512;
	ofSoundStreamSetup(settings);

	// Hidden defaults for newly created attractors.
	// These do not need to be shown in the GUI,
	// but they must still be initialized.
	attractorMass.set("New Attractor Size", 120.0, 20.0, 400.0);
	attractorRadius.set("New Attractor Radius", 90.0, 20.0, 200.0);

	// GUI
	gui.setup("Gravitone");
	gui.add(trailAlpha.set("Trail Alpha", 120, 0, 255));

	// Controls for selected attractor only
	gui.add(selectedAttractorMass.set("Selected Size", 100.0, 10.0, 700.0));
	gui.add(selectedAttractorRadius.set("Selected Radius", 90.0, 20.0, 400.0));

	// Speed is a multiplier, not a tiny raw float
	gui.add(selectedAngularSpeed.set("Selected Speed", 1.0, 0.25, 4.0));

	gui.add(masterVolume.set("Master Volume", 0.15, 0.0, 0.5));
	gui.add(releaseDecay.set("Release Decay", 0.999f, 0.90f, 0.9999f));
	gui.add(showZones.set("Show Zones", true));
	gui.add(showGui.set("Show GUI", true));

	// Start with two attractors
	spawnAttractorAt(ofGetWidth() * 0.35f, ofGetHeight() * 0.5f);
	spawnAttractorAt(ofGetWidth() * 0.65f, ofGetHeight() * 0.5f);

	// Start with a few movers
	for (int i = 0; i < 5; i++) {
		spawnMoverAt(ofRandomWidth(), ofRandomHeight());
	}
}

int ofApp::getMidiFromX(float x) const {
	// Horizontal position maps to a usable pitch range
	return (int)ofMap(x, 0, ofGetWidth(), 24, 96, true);
}

void ofApp::loadSelectedAttractorToGui() {
	if (selectedAttractor >= 0 && selectedAttractor < (int)attractors.size()) {
		selectedAttractorMass = attractors[selectedAttractor].mass;
		selectedAttractorRadius = attractors[selectedAttractor].influenceRadius;
		selectedAngularSpeed = attractors[selectedAttractor].angularSpeed;
	}
}

void ofApp::spawnMoverAt(float x, float y) {
	if (attractors.empty()) return;

	Mover m;
	m.setup(x, y);

	// Attach mover to the closest attractor
	int closest = getClosestAttractorIndex(ofVec2f(x, y));
	m.parentIndex = closest;

	movers.push_back(m);
}

void ofApp::spawnAttractorAt(float x, float y) {
	Attractor a;

	int midiNote = getMidiFromX(x);
	a.setup(x, y, attractorMass, attractorRadius, midiNote);

	attractors.push_back(a);
}

int ofApp::getClosestAttractorIndex(const ofVec2f& pos) const {
	if (attractors.empty()) return -1;

	int closestIndex = 0;
	float closestDistance = pos.distance(attractors[0].position);

	for (int i = 1; i < (int)attractors.size(); i++) {
		float d = pos.distance(attractors[i].position);
		if (d < closestDistance) {
			closestDistance = d;
			closestIndex = i;
		}
	}
	return closestIndex;
}

void ofApp::deleteNearestObject(float x, float y) {
	ofVec2f mousePos(x, y);

	// Delete mover first
	for (int i = (int)movers.size() - 1; i >= 0; i--) {
		if (mousePos.distance(movers[i].position) < 12.0f) {
			movers.erase(movers.begin() + i);
			return;
		}
	}

	// Otherwise delete attractor
	for (int i = (int)attractors.size() - 1; i >= 0; i--) {
		if (mousePos.distance(attractors[i].position) < 18.0f) {
			attractors.erase(attractors.begin() + i);

			if (selectedAttractor == i) {
				selectedAttractor = -1;
				isDraggingAttractor = false;
			} else if (selectedAttractor > i) {
				selectedAttractor -= 1;
			}

			// Reassign movers whose parent attractor was removed
			for (auto& m : movers) {
				if (m.parentIndex == i) {
					m.parentIndex = getClosestAttractorIndex(m.position);
				} else if (m.parentIndex > i) {
					m.parentIndex -= 1;
				}
			}

			return;
		}
	}
}

void ofApp::triggerSound(int midiNote, float amp) {
	float freq = 440.0f * pow(2.0f, (midiNote - 69) / 12.0f);

	ofScopedLock lock(audioMutex);
	freqs.push_back(freq);
	phases.push_back(0.0f);
	amps.push_back(amp);
}

void ofApp::spawnRipple(const Attractor& attractor) {
	Ripple r;
	r.position = attractor.position;
	r.radius = sqrt(attractor.mass) * 1.2f;
	r.maxRadius = attractor.influenceRadius;
	r.alpha = 220.0f;
	r.speed = 5.0f;
	ripples.push_back(r);
}

void ofApp::audioOut(ofSoundBuffer& buffer) {
	ofScopedLock lock(audioMutex);

	for (size_t i = 0; i < buffer.getNumFrames(); i++) {
		float sample = 0.0f;

		for (int j = (int)freqs.size() - 1; j >= 0; j--) {
			sample += sin(phases[j]) * amps[j];

			phases[j] += TWO_PI * freqs[j] / sampleRate;
			amps[j] *= releaseDecay;

			if (amps[j] < 0.001f) {
				freqs.erase(freqs.begin() + j);
				phases.erase(phases.begin() + j);
				amps.erase(amps.begin() + j);
			}
		}

		sample *= masterVolume;

		buffer[i * 2] = sample;
		buffer[i * 2 + 1] = sample;
	}
}

void ofApp::resetAll() {
	movers.clear();
	attractors.clear();
	ripples.clear();

	{
		ofScopedLock lock(audioMutex);
		freqs.clear();
		phases.clear();
		amps.clear();
	}

	selectedAttractor = -1;
	isDraggingAttractor = false;

	ofBackground(200);
}

int ofApp::getAttractorAtPosition(float x, float y) const {
	ofVec2f mousePos(x, y);

	for (int i = (int)attractors.size() - 1; i >= 0; i--) {
		float d = mousePos.distance(attractors[i].position);
		if (d < 20.0f) {
			return i;
		}
	}
	return -1;
}

void ofApp::update() {
	// Apply GUI only to the selected attractor
	if (selectedAttractor >= 0 && selectedAttractor < (int)attractors.size()) {
		attractors[selectedAttractor].mass = selectedAttractorMass;
		attractors[selectedAttractor].influenceRadius = selectedAttractorRadius;
		attractors[selectedAttractor].angularSpeed = selectedAngularSpeed;
	}

	// Base speed for all orbit motion
	float baseSpeed = 0.01f;

	for (int i = 0; i < (int)movers.size(); i++) {
		int idx = movers[i].parentIndex;
		if (idx < 0 || idx >= (int)attractors.size()) continue;

		Attractor& a = attractors[idx];

		// Keep mover exactly on the orange ring
		movers[i].orbitRadius = a.influenceRadius;

		// Save previous normalized angle before update
		float prevTheta = fmod(movers[i].theta, TWO_PI);
		if (prevTheta < 0) prevTheta += TWO_PI;

		// Update orbit
		movers[i].update(a.position, baseSpeed * a.angularSpeed);

		// Current normalized angle after update
		float currentTheta = fmod(movers[i].theta, TWO_PI);
		if (currentTheta < 0) currentTheta += TWO_PI;

		// Trigger only when crossing the top point.
		// In this coordinate system:
		// theta = 0 -> right
		// theta = PI/2 -> down
		// theta = PI -> left
		// theta = 3PI/2 -> up
		float triggerAngle = 1.5f * PI;
		bool crossedTop = false;

		if (prevTheta <= currentTheta) {
			// Normal case: no wrap-around
			crossedTop = (prevTheta < triggerAngle && currentTheta >= triggerAngle);
		} else {
			// Wrapped around from near TWO_PI back to 0
			crossedTop = (prevTheta < triggerAngle || currentTheta >= triggerAngle);
		}

		if (crossedTop) {
			if (!a.isMuted) {
				// Attractor size controls note volume
				float amp = ofMap(a.mass, 20.0f, 400.0f, 0.05f, 1.0f, true);
				triggerSound(a.midiNote, amp);
				spawnRipple(a);
			}
		}
	}

	// Ripple animation
	for (int i = (int)ripples.size() - 1; i >= 0; i--) {
		ripples[i].radius += ripples[i].speed;
		ripples[i].alpha -= 6.0f;

		if (ripples[i].radius > ripples[i].maxRadius || ripples[i].alpha <= 0.0f) {
			ripples.erase(ripples.begin() + i);
		}
	}
}

void ofApp::draw() {
	ofSetColor(200, trailAlpha);
	ofDrawRectangle(0, 0, ofGetWidth(), ofGetHeight());

	// Draw ripple effect first
	for (const auto& r : ripples) {
		ofNoFill();
		ofSetColor(255, 140, 80, r.alpha);
		ofSetLineWidth(2.0f);
		ofDrawCircle(r.position, r.radius);
		ofFill();
	}
	ofSetLineWidth(1.0f);

	for (const auto& a : attractors) {
		a.draw(showZones);
	}

	for (const auto& m : movers) {
		m.draw();
	}

	// Selected attractor highlight
	if (selectedAttractor >= 0 && selectedAttractor < (int)attractors.size()) {
		ofNoFill();
		ofSetColor(80, 160, 255);
		ofDrawCircle(attractors[selectedAttractor].position,
					 attractors[selectedAttractor].influenceRadius + 10.0f);
		ofFill();

		ofSetColor(100);
		string info =
			"Selected Note: " + ofToString(attractors[selectedAttractor].midiNote) +
			"   Size: " + ofToString(attractors[selectedAttractor].mass, 1) +
			"   Radius: " + ofToString(attractors[selectedAttractor].influenceRadius, 1) +
			"   Speed: " + ofToString(attractors[selectedAttractor].angularSpeed, 2);
		ofDrawBitmapString(info, 10, 180);
	}

	ofSetColor(100);
	string modeText = spawnMoverMode ? "MODE: MOVER" : "MODE: ATTRACTOR";
	ofDrawBitmapString(modeText, 10, 20);
	ofDrawBitmapString("Left click: select or create", 10, 40);
	ofDrawBitmapString("Drag: move attractor", 10, 60);
	ofDrawBitmapString("Up/Down or Scroll: pitch", 10, 80);
	ofDrawBitmapString("M: mute selected attractor", 10, 100);
	ofDrawBitmapString("Delete: remove selected attractor", 10, 120);
	ofDrawBitmapString("M + Delete: clear all movers", 10, 140);

	if (showGui) {
		gui.draw();
	}
}

void ofApp::mousePressed(int x, int y, int button) {
	if (button == OF_MOUSE_BUTTON_LEFT) {
		int clickedAttractor = getAttractorAtPosition(x, y);

		if (clickedAttractor >= 0) {
			selectedAttractor = clickedAttractor;
			isDraggingAttractor = true;
			lastMouseX = x;
			lastMouseY = y;
			loadSelectedAttractorToGui();
			return;
		}

		if (spawnMoverMode) {
			spawnMoverAt(x, y);
		} else {
			spawnAttractorAt(x, y);
		}
	}

	if (button == OF_MOUSE_BUTTON_RIGHT) {
		deleteNearestObject(x, y);
	}
}

void ofApp::mouseDragged(int x, int y, int button) {
	if (button != OF_MOUSE_BUTTON_LEFT) return;
	if (selectedAttractor < 0 || selectedAttractor >= (int)attractors.size()) return;
	if (!isDraggingAttractor) return;

	float dx = x - lastMouseX;
	float dy = y - lastMouseY;

	attractors[selectedAttractor].position.x += dx;
	attractors[selectedAttractor].position.y += dy;

	attractors[selectedAttractor].position.x =
		ofClamp(attractors[selectedAttractor].position.x, 0.0f, (float)ofGetWidth());

	attractors[selectedAttractor].position.y =
		ofClamp(attractors[selectedAttractor].position.y, 0.0f, (float)ofGetHeight());

	lastMouseX = x;
	lastMouseY = y;
}

void ofApp::mouseReleased(int x, int y, int button) {
	isDraggingAttractor = false;
}

void ofApp::mouseScrolled(int x, int y, float scrollX, float scrollY) {
	if (selectedAttractor < 0 || selectedAttractor >= (int)attractors.size()) return;

	int step = ofGetKeyPressed(OF_KEY_SHIFT) ? 12 : 1;

	scrollAccumulator += scrollY;
	float threshold = 1.5f;

	if (scrollAccumulator >= threshold) {
		attractors[selectedAttractor].midiNote += step;
		scrollAccumulator = 0.0f;
	}
	else if (scrollAccumulator <= -threshold) {
		attractors[selectedAttractor].midiNote -= step;
		scrollAccumulator = 0.0f;
	}

	attractors[selectedAttractor].midiNote =
		ofClamp(attractors[selectedAttractor].midiNote, 24, 96);
}

void ofApp::keyPressed(int key) {
	if (key == ' ') {
		spawnMoverMode = !spawnMoverMode;
	}

	if (key == 'g' || key == 'G') {
		showGui = !showGui;
	}

	if (key == 'r' || key == 'R') {
		resetAll();
	}

	if (key == 'f' || key == 'F') {
		ofToggleFullscreen();
	}

	if (key == OF_KEY_ESC) {
		selectedAttractor = -1;
		isDraggingAttractor = false;
	}

	// M + Delete = clear all movers
	if ((key == OF_KEY_DEL || key == OF_KEY_BACKSPACE) &&
		(ofGetKeyPressed('m') || ofGetKeyPressed('M'))) {
		movers.clear();
		return;
	}

	// Delete selected attractor
	if (key == OF_KEY_DEL || key == OF_KEY_BACKSPACE) {
		if (selectedAttractor >= 0 && selectedAttractor < (int)attractors.size()) {
			attractors.erase(attractors.begin() + selectedAttractor);
			selectedAttractor = -1;
			isDraggingAttractor = false;

			for (auto& m : movers) {
				m.parentIndex = getClosestAttractorIndex(m.position);
			}
		}
	}

	// Mute selected attractor
	if (key == 'm' || key == 'M') {
		if (selectedAttractor >= 0 && selectedAttractor < (int)attractors.size()) {
			attractors[selectedAttractor].isMuted = !attractors[selectedAttractor].isMuted;
		}
	}

	// Pitch change for selected attractor
	if (selectedAttractor >= 0 && selectedAttractor < (int)attractors.size()) {
		int step = ofGetKeyPressed(OF_KEY_SHIFT) ? 12 : 1;

		if (key == OF_KEY_UP) {
			attractors[selectedAttractor].midiNote += step;
			attractors[selectedAttractor].midiNote =
				ofClamp(attractors[selectedAttractor].midiNote, 24, 96);
		}

		if (key == OF_KEY_DOWN) {
			attractors[selectedAttractor].midiNote -= step;
			attractors[selectedAttractor].midiNote =
				ofClamp(attractors[selectedAttractor].midiNote, 24, 96);
		}
	}
}
