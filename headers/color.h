#pragma once
#include "rtgeneral.h"
#include "interval.h"
#include <cmath>

using color = vec3;

inline double gamma_val = 2.2;

inline double gamma_encode(double value) {
	return (std::pow(value, 1 / gamma_val));
}

inline color tonemap(const color& c) {
	return color(c[0] / (c[0] + 1), c[1] / (c[1] + 1), c[2] / (c[2] + 1));
}
inline color whitepoint_tonemap(const color& c) {
	double whitepoint = 0.75;
	color whitepoint_scaler = color(1 + c[0] * whitepoint, 1 + c[1] * whitepoint, 1 + c[2] * whitepoint);
	color numerator = whitepoint_scaler * c;
	return color(numerator[0] / (c[0] + 1), numerator[1] / (c[1] + 1), numerator[2] / (c[2] + 1));
}
inline void write_color(std::ostream& out, const color& c) {

	color tonemapped = whitepoint_tonemap(c);

	double r = gamma_encode(c[0]);
	double g = gamma_encode(c[1]);
	double b = gamma_encode(c[2]);
	
	interval intensity = interval(0, 0.999);
	

	int r2 = int(intensity.clamp(r) * 255.999);
	int g2 = int(intensity.clamp(g) * 255.999);
	int b2 = int(intensity.clamp(b) * 255.999);
	
	if (std::isnan(r) || std::isinf(r) || std::isnan(g) || std::isinf(g) || std::isnan(b) || std::isinf(b)) {
		//default to magenta in case of invalid value
		r2 = 255;
		g2 = 0;
		b2 = 255;
	}

	out << r2 << ' ' << g2 << ' ' << b2 << ' ';
}


