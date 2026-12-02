#pragma once
#include "rtgeneral.h"

class vec3 {
	public:
		double e[3]; //array that stores the 3 points

		vec3() : e{ 0,0,0 } {} //empty constructor (uses initialization list)
		vec3(double x, double y, double z) : e{ x,y,z } {} //filled constructor (uses initialization list)

		//getters (constant means it won't modify the instance variables)
		double x() const { return e[0]; }
		double y() const { return e[1]; }
		double z() const { return e[2]; }

		vec3 operator-() const { return vec3(-e[0], -e[1], -e[2]); } // when object is used with -, return a new vec3 with negative versions of the values
		double operator[](int i) const { return e[i]; } //treats it like a list, returning the index i of the vector
		double& operator[](int i) { return e[i]; } //similar to the last one but lets you modify it

		//operator overloading that affects the data in the object
		vec3& operator+=(const vec3& v) {
			e[0] += v[0];
			e[1] += v[1];
			e[2] += v[2];
			return *this;
		}
		vec3& operator*=(double d) {
			e[0] *= d;
			e[1] *= d;
			e[2] *= d;
			return *this;
		}
		vec3& operator*=(const vec3& v) {
			e[0] *= v[0];
			e[1] *= v[1];
			e[2] *= v[2];
			return *this;
		}
		vec3& operator/=(double d) {
			return *this *= 1/d;
		}
		double length_squared() const {
			return ((e[0]) * (e[0]) + (e[1]) * (e[1]) + (e[2]) * (e[2]));
		}
		double length() const {
			return std::sqrt(length_squared());
		}
		bool near_zero() {
			double n = 1e-8;
			return (std::fabs(e[0]) < 1e-8 && std::fabs(e[1]) < 1e-8 && std::fabs(e[2]) < 1e-8);
		}
		
		static vec3 random() {
			return vec3(random_double(), random_double(), random_double());
		}
		static vec3 random(double min, double max) {
			return vec3(random_double(min, max), random_double(min, max), random_double(min, max));
		}
};

//says all instances of point3 have the same properties as vec3
using point3 = vec3;


//outputs vectors
inline std::ostream& operator<<(std::ostream& out, const vec3& v) {
	return out << "(" << v[0] << ", " << v[1] << ", " << v[2] << ")";
}
//vector-vector operations
inline vec3 operator+(const vec3& v1, const vec3& v2) {
	return vec3(v1[0] + v2[0], v1[1] + v2[1], v1[2] + v2[2]);
}
inline vec3 operator-(const vec3& v1, const vec3& v2) {
	return vec3(v1[0] - v2[0], v1[1] - v2[1], v1[2] - v2[2]);
}
inline vec3 operator*(const vec3& v1, const vec3& v2) {
	return vec3(v1[0] * v2[0], v1[1] * v2[1], v1[2] * v2[2]);
}
inline vec3 operator/(const vec3& v1, const vec3& v2) {
	return vec3(v1[0] / v2[0], v1[1] / v2[1], v1[2] / v2[2]);
}

inline vec3 operator*(double s, const vec3& v) {
	return vec3(v[0] * s, v[1] * s, v[2] * s);
}
inline vec3 operator*(const vec3& v, double s) {
	return s * v;
}
inline vec3 operator/(const vec3& v, double s) {
	return v * (1/s);
}


//gives a number indicating how much the vectors point in the same direction
inline double dot(const vec3& v1, const vec3& v2) {
	return (v1[0] * v2[0] + v1[1] * v2[1] + v1[2] * v2[2]);
}

/*
	|  i   j    k |
	| v1x v1y v1z |
	| v2x v2y v2z |
*/
// creates a vector perpendicular to the parallelogram formed by the inputted vectors
inline vec3 cross(const vec3& v1, const vec3& v2) {
	return(vec3(v1[1] * v2[2] - v1[2] * v2[1], v1[2] * v2[0] - v1[0] * v2[2], v1[0] * v2[1] - v1[1] * v2[0]));
}

//normalizes vectors
inline vec3 unit_vector(const vec3& v) {
	return v / (v.length()+1e-30);
}

inline vec3 random_unit_vector() {
	return unit_vector(vec3(normal_random_double(), normal_random_double(), normal_random_double()));
}
inline vec3 random_on_hemisphere(const vec3& normal) {
	vec3 current_vector = random_unit_vector();
	// positive dot product means they point in same direction, negative means opposite
	if (dot(current_vector, normal) >= 0) {
		return current_vector;
	}
	else {
		return -current_vector;
	}
}
inline vec3 random_in_unit_disk() {
	while (true) {
		vec3 v = vec3(random_double(-1, 1), random_double(-1, 1), 0);
		if (v.length_squared() < 1) {
			return v;
		}
	}
}

//generates a vector that points to some point on an a cap on an imaginary sphere surrounding the hit point
inline vec3 random_on_cap(double radius, double dist_squared) {
	double a = random_double(); //controls radius from center of cap
	double b = random_double(); //controls rotation around center

	
	double h = 1 - std::sqrt((radius * radius) / dist_squared); // distance of the cap from its outermost part to innermost
	double z = 1 - h * a; //picks somewhere randomly from 1 (edge of the sphere) to 1 - h (bottom of the cap)

	//a point on the circle cross section that surrounds z is radius r away from z
	//tracing z from the origin, and r from z, a right angle triangle is formed with the hypotenuse as the radius
	//sinze this is a unit sphere, the radius is one so using pythag it can be solved like this
	double r = std::sqrt(1 - z * z);

	double theta = b * 2 * PI; //picks some point along that circle

	//using terms of radius and angles is a polar coordinate so it can be converted to cartesian 3d
	//converts to cartesian plane
	double x = r * std::cos(theta);
	double y = r * std::sin(theta);
	return vec3(x, y, z);

}

inline vec3 reflect(const vec3& v, const vec3& normal) {
	//gets perpendicular component with respect to normal and adds twice to reverse it
	return v - ((2 * dot(v, normal)) * normal);
}

inline vec3 refract(const vec3& v, const vec3& normal, double refract_ratio) {
	double cos_t = std::fmin(dot(-v, normal), 1.0);
	vec3 r_perp = refract_ratio * (v + cos_t * normal);
	vec3 r_para = -normal * std::sqrt(std::fabs(1 - (r_perp.length_squared())));
	return (r_perp + r_para);
}