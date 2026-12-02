#pragma once
#include "vec3.h"

/* ray_start is a point in space, contains no direction or length
* ray_direction points somewhere from the ray_start
* t determines how far it points */

class ray {
	private:
		point3 ray_start;
		vec3 ray_direction;
		double tm=0;

	public:
		ray() {}
		ray(point3 A, vec3 b, double time) : ray_start(A), ray_direction(b), tm(time) {}
		ray(point3 A, vec3 b) : ray_start(A), ray_direction(b) {}

		const point3& start() const { return ray_start; }
		const vec3& direction() const { return ray_direction; }
		double time() const { return tm; }

		point3 at(double t) const {
			return ray_start + (ray_direction * t);
		}
};