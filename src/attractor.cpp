//
//  attractor.cpp
//  Gravitone
//
//  Created by slominu on 3/14/26.
//

#include "attractor.hpp"

static string midiToNoteName(int midi) {
	static string names[12] = {
		"C","C#","D","D#","E","F",
		"F#","G","G#","A","A#","B"
	};

	int note = midi % 12;
	int octave = (midi / 12) - 1;

	return names[note] + ofToString(octave);
}

Attractor::Attractor() {
	position.set(0, 0);
	mass = 120.0f;
	influenceRadius = 80.0f;
	midiNote = 60;
	angularSpeed = 1.0f;   // multiplier
	isMuted = false;
}

void Attractor::setup(float x, float y, float sizeValue, float zoneRadius, int note) {
	position.set(x, y);
	mass = sizeValue;
	influenceRadius = zoneRadius;
	midiNote = note;

	// Start with a moderate speed multiplier
	angularSpeed = ofRandom(0.75f, 1.75f);

	isMuted = false;
}

void Attractor::draw(bool showZone) const {
	if (showZone) {
		ofNoFill();

		if (isMuted) {
			ofSetColor(120, 120, 120, 70);
		} else {
			ofSetColor(255, 140, 80, 80);
		}

		ofDrawCircle(position, influenceRadius);
	}

	// Core size is based on "mass"
	float coreRadius = sqrt(mass) * 1.2f;

	ofFill();

	if (isMuted) {
		ofSetColor(120, 120, 120, 200);
	} else {
		ofSetColor(255, 140, 80, 220);
	}

	ofDrawCircle(position, coreRadius);

	string label = midiToNoteName(midiNote);
	if (isMuted) {
		label += " [M]";
	}

	ofSetColor(255);
	ofDrawBitmapString(label, position.x + 14, position.y - 14);
}
