#pragma once

class aabb {
	private:
		interval x;
		interval y;
		interval z;

		void pad() {
			double padding = 0.0001;
			if (x.size() < padding) { x = x.expand(padding); }
			if (y.size() < padding) { y = y.expand(padding); }
			if (z.size() < padding) { z = z.expand(padding); }
		}

	public:
		static const aabb empty;
		static const aabb universe;

		aabb(){}

		aabb(const interval& x, const interval& y, const interval& z) : x(x), y(y), z(z) { pad(); }
		
		//uses points to hold min and max for 3 dimensions
		aabb(const point3& a, const point3& b) {
			x = (a[0] <= b[0]) ? interval(a[0], b[0]) : interval(b[0], a[0]);
			y = (a[1] <= b[1]) ? interval(a[1], b[1]) : interval(b[1], a[1]);
			z = (a[2] <= b[2]) ? interval(a[2], b[2]) : interval(b[2], a[2]);
			pad();
		}

		aabb(const aabb& a, const aabb& b) {
			x = interval(a.x, b.x);
			y = interval(a.y, b.y);
			z = interval(a.z, b.z);
			pad();
		}



		//returns requested interval
		const interval& axis_interval(int n) const {
			if (n == 1) { return y; }
			if (n == 2) { return z; }
			return x;
		}

		bool hit(const ray& r_in, interval r_interval) const {
			const point3& ray_start = r_in.start();
			const point3& ray_direction = r_in.direction();


			for (int i = 0; i < 3; i++) {
				const interval& current_axis = axis_interval(i);

				double direction_denominator = 1.0 / ray_direction[i];

				//calculates intersection points
				double t0 = (current_axis.min - ray_start[i]) * direction_denominator;
				double t1 = (current_axis.max - ray_start[i]) * direction_denominator;

				if (t0 > t1) {
					std::swap(t0, t1);
				}

				r_interval.min = std::fmax(r_interval.min, t0);
				r_interval.max = std::fmin(r_interval.max, t1);

				//if (t0 < t1) {
				//	if (r_interval.min < t0) { r_interval.min = t0; }
				//	if (r_interval.max > t1) { r_interval.max = t1; }
				//}
				//else {
				//	if (r_interval.min < t1) { r_interval.min = t1; }
				//	if (r_interval.max > t0) { r_interval.max = t0; }
				//}

				if (r_interval.max <= r_interval.min) {
					return false;
				}
			}
			return true;
		}

		int longest_axis() const {
			if (x.size() > y.size() && x.size() > z.size()) {
				return 0;
			}
			if (y.size() > z.size()) {
				return 1;
			}
			return 2;
		}
		
};

inline const aabb aabb::empty = aabb(interval::empty, interval::empty, interval::empty);
inline const aabb aabb::universe = aabb(interval::universe, interval::universe, interval::universe);

inline aabb operator+(const vec3& shift, const aabb& box) {
	return aabb(box.axis_interval(0) + shift[0], box.axis_interval(1) + shift[1], box.axis_interval(2) + shift[2]);
}

inline aabb operator+(const aabb& box, const vec3& shift) {
	return shift + box;
}