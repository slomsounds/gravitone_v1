//
//  mover.cpp
//  Gravitone
//
//  Created by slominu on 3/14/26.
//

#include "mover.hpp"

Mover::Mover() {
	position.set(0, 0);
	parentIndex = -1;
	theta = 0.0f;
	orbitRadius = 60.0f;
}

void Mover::setup(float x, float y) {
	position.set(x, y);

	// Random starting angle so movers are out of phase
	theta = ofRandom(TWO_PI);

	// Random orbit radius around parent attractor
	orbitRadius = ofRandom(40.0f, 120.0f);

	parentIndex = -1;
}

void Mover::update(const ofVec2f& center, float angularSpeed) {
	theta += angularSpeed;

	position.x = center.x + cos(theta) * orbitRadius;
	position.y = center.y + sin(theta) * orbitRadius;
}

void Mover::draw() const {
	ofSetColor(130);
	ofDrawCircle(position, 4.0f);
}
