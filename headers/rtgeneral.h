#pragma once
#include <cmath>
#include <limits>
#include <iostream>
#include <memory>
#include <cstdlib>
#include <random>


using std::shared_ptr;
using std::make_shared;

const double infinity = std::numeric_limits<double>::infinity();
const double PI =  3.1415926535897932385;

inline double degrees_to_radians(double degree) {
	return degree * (PI/180);
}
inline double radians_to_degrees(double radian) {
	return (radian * 180) / PI;
}

inline double random_double() {

	//creates an rng object using device hardware details; {} quickly instantiates an object and () calls it like method to generate a seed
	thread_local std::mt19937 generator = std::mt19937(std::random_device{}());
	thread_local std::uniform_real_distribution<double> scale = std::uniform_real_distribution<double>(0, 1);
	return scale(generator);
}
inline double normal_random_double() {
	//creates an rng object using device hardware details; {} quickly instantiates an object and () calls it like method to generate a seed
	thread_local std::mt19937 generator = std::mt19937(std::random_device{}());
	thread_local std::normal_distribution<double> scale = std::normal_distribution<double>(0, 1);
	return scale(generator);
}
inline double random_double(double min, double max) {
	return min + (max - min) * random_double();
}
inline double normal_random_double(double min, double max) {
	return min + (max - min) * normal_random_double();
}
inline double random_int(int min, int max) {
	return int(random_double(min, max + 1));
}

#include "vec3.h"
#include "ray.h"
#include "color.h"
#include "interval.h"