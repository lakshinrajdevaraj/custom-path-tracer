#pragma once
#include "rtgeneral.h"

class interval {
	public:
		double min;
		double max;

		interval() : min(+infinity), max(-infinity) {}
		interval(double n, double x) : min(n), max(x) {}
		interval(const interval& a, const interval& b) {
			min = a.min <= b.min ? a.min : b.min;
			max = a.max >= b.max ? a.max : b.max;
		}

		double size() const {
			return max - min;
		}
		//closed interval
		bool contains(double a) const {
			return (a >= min && a <= max);
		}
		//open interval
		bool surrounds(double a) const {
			return (a > min && a < max);
		}
		static const interval empty;
		static const interval universe;

		double clamp(double x) const {
			if (x < min) { return min; }
			if (x > max) { return max; }
			return x;
		}

		interval expand(double change) {
			double padding = change / 2;
			return (interval(min - padding, max + padding));
		}
};

inline const interval interval::empty = interval();
inline const interval interval::universe = interval(-infinity, infinity);

inline interval operator+(double a, const interval& target) {
	return interval(target.min + a, target.max + a);
}
inline interval operator+(const interval& target, double a) {
	return a + target;
}