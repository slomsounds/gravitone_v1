//
//  attractor.hpp
//  Gravitone
//
//  Created by slominu on 3/14/26.
//

#ifndef attractor_hpp
#define attractor_hpp
#include "ofMain.h"

class Attractor {
public:
	Attractor();

	// sizeValue is visual size and also used as volume source
	void setup(float x, float y, float sizeValue, float zoneRadius, int note);

	void draw(bool showZone = true) const;

	ofVec2f position;

	// Used as visual size and note volume source
	float mass;

	// Visual orbit ring
	float influenceRadius;

	// MIDI pitch
	int midiNote;

	// Speed multiplier:
	// 1.0 = base speed, 2.0 = twice as fast, 0.5 = half speed
	float angularSpeed;

	bool isMuted;
};
#include <stdio.h>


#endif /* attractor_hpp */
