//
//  mover.hpp
//  Gravitone
//
//  Created by slominu on 3/14/26.
//
#define mover_hpp

#pragma once
#include "ofMain.h"

class Mover {
public:
	Mover();

	// Initialize mover with a position.
	// The actual orbit center will be assigned later via parentIndex.
	void setup(float x, float y);

	// Orbit around a center point using angular speed.
	void update(const ofVec2f& center, float angularSpeed);

	void draw() const;

	ofVec2f position;

	// Which attractor this mover belongs to
	int parentIndex;

	// Orbit state
	float theta;
	float orbitRadius;
};
