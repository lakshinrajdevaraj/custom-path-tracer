#pragma once
#include "hittable.h"
#include "material.h"
#include "texture.h"

class constant_medium : public hittable {
	private:
		shared_ptr<hittable> shape; //the shape the volume takes on in the scene
		double density_denom; //more density means more likely to scatter rays
		shared_ptr<material> mat;

	public:
		constant_medium(shared_ptr<hittable> shape, double density, shared_ptr<texture> tex) : shape(shape), density_denom(-1 / density), mat(make_shared<isotropic>(tex)) {

		}
		constant_medium(shared_ptr<hittable> shape, double density, const color& col) : shape(shape), density_denom(-1 / density), mat(make_shared<isotropic>(col)) {

		}

		bool hit(const ray& r, interval range, hit_record& record) const override {

			hit_record rec1; //find where it first enters the volume
			hit_record rec2; //find where it exits the volume

			if (!shape->hit(r, range, rec1)) {
				return false; //terminate if the ray never hits the volume
			}

			//pick up from where rec1 hit to see if the ray leaves
			if (!shape->hit(r, interval(rec1.t + 0.0001, INFINITY), rec2)) {
				return false;
			}
			
			//cut the line in case the ray intersects with the volume outside its range
			rec2.t = std::fmin(rec2.t, range.max);
			rec1.t = std::fmax(rec1.t, range.min);

			if (rec2.t <= rec1.t) {
				return false; //if rec2 is less, it means this volume is outside the range of the ray
			}
			if (rec1.t < 0) {
				rec1.t = 0; //don't include the parts where the ray has to move backwards
			}

			double dist_in_cloud = rec2.t - rec1.t;//how far the ray travels inside the volume
			//using the infinite limit definition of e and binomial probability distribution this formula can be derived
			//for the maximum distance the ray can travel before being scattered
			double max_dist = density_denom * std::log(random_double());

			if (dist_in_cloud < max_dist) {
				return false; //the ray didn't get past the scatter distance so return false
			}

			//set the hit t to the max distance where it scatters
			record.t = rec1.t + max_dist; 
			record.hit_point = r.at(record.t);

			//set the normal really low so it doesn't weigh into the averaging for the bilater filter buffers
			//not 0 just to protect against 0 division
			record.normal = vec3(1e-6, 1e-6, 1e-6);
			record.front_face = true; // fog and smoke doesn't have a surface so this doesn't actually matter
			record.mat = mat;
			return true;
		}

		const vec3 random_direction(const point3& hit, double time = 0) const override {
			return shape->random_direction(hit, time);
		}

		double pdf(const point3& hit, const vec3& dir, double time = 0) const override {
			return shape->pdf(hit, dir, time);
		}

		shared_ptr<material> get_mat() const override {
			return mat;
		}

		aabb bounding_box() const override {
			return shape->bounding_box();
		}
};