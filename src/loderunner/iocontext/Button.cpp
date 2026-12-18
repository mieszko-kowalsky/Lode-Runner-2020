#include "Button.h"
#include <chrono>

static float getRealTimeSec() {
	using namespace std::chrono;
	static const auto start = steady_clock::now();
	return duration<float>(steady_clock::now() - start).count();
}

void Button::setImpulseTime(float time) { impulseTime = time; }

void Button::detect(bool physPush) {
	release = (pushed && !physPush);
	pushed = physPush;
}

bool Button::simple() {
	if (pushed) {
		if (!simplePushed) { simplePushed = true; return true; }
		return false;
	}
	simplePushed = false;
	return false;
}

bool Button::impulse() {
	if (pushed) {
		float cur = getRealTimeSec();
		if (cur - lastImpulse > impulseTime) { lastImpulse = cur; return true; }
	}
	return false;
}

bool Button::continuous() { return pushed; }
bool Button::released() { return release; }
