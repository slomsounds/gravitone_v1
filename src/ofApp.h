
#pragma once

#include "ofMain.h"
#include "mover.hpp"
#include "attractor.hpp"
#include "ofxGui.h"
#include <vector>

class ofApp : public ofBaseApp {
public:
	void setup() override;
	void update() override;
	void draw() override;

	void keyPressed(int key) override;
	void mousePressed(int x, int y, int button) override;
	void mouseDragged(int x, int y, int button) override;
	void mouseReleased(int x, int y, int button) override;
	void mouseScrolled(int x, int y, float scrollX, float scrollY) override;

	// Object creation / deletion
	void spawnMoverAt(float x, float y);
	void spawnAttractorAt(float x, float y);
	void deleteNearestObject(float x, float y);

	// Selection helpers
	int getAttractorAtPosition(float x, float y) const;
	void loadSelectedAttractorToGui();

	// Utility
	int getClosestAttractorIndex(const ofVec2f& pos) const;
	int getMidiFromX(float x) const;

	// Audio
	void triggerSound(int midiNote, float amp = 1.0f);
	void audioOut(ofSoundBuffer& buffer) override;
	void resetAll();

	// Ripple effect
	void spawnRipple(const Attractor& attractor);

	// Main scene objects
	vector<Mover> movers;
	vector<Attractor> attractors;

	// Audio state
	ofMutex audioMutex;
	float sampleRate = 44100.0f;
	vector<float> phases;
	vector<float> freqs;
	vector<float> amps;

	// Visual ripple
	struct Ripple {
		ofVec2f position;
		float radius = 0.0f;
		float maxRadius = 100.0f;
		float alpha = 255.0f;
		float speed = 4.0f;
	};
	vector<Ripple> ripples;

	// Selection
	int selectedAttractor = -1;
	bool isDraggingAttractor = false;
	float lastMouseX = 0.0f;
	float lastMouseY = 0.0f;

	// Scroll pitch control smoothing
	float scrollAccumulator = 0.0f;

	// Object creation mode
	bool spawnMoverMode = true;

	// GUI
	ofxPanel gui;

	// Visual / audio settings
	ofParameter<float> trailAlpha;
	ofParameter<float> masterVolume;
	ofParameter<float> releaseDecay;
	ofParameter<bool> showZones;
	ofParameter<bool> showGui;

	// Hidden defaults for newly created attractors
	ofParameter<float> attractorMass;
	ofParameter<float> attractorRadius;

	// GUI controls for currently selected attractor
	ofParameter<float> selectedAttractorMass;
	ofParameter<float> selectedAttractorRadius;
	ofParameter<float> selectedAngularSpeed;
};
