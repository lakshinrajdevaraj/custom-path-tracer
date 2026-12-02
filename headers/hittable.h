#pragma once
#include "rtgeneral.h"
#include "aabb.h"

class material;

class hit_record {
	public:
		point3 hit_point;
		vec3 normal;
		double t;
		shared_ptr<material> mat;
		bool front_face;
		//what the 3d hit point is on a 2d map
		double u = 0;
		double v = 0;
		void set_face_normal(const ray& r, const vec3& out_normal) {
			front_face = dot(r.direction(), out_normal) < 0;
			normal = front_face ? out_normal : -out_normal;
		}

};

class hittable {
	public:
		virtual ~hittable() = default; //destructor
		//checks if the ray hits this hittable
		virtual bool hit(const ray& r, interval range, hit_record& record) const = 0;
		virtual aabb bounding_box() const = 0;
		virtual double pdf(const point3& hit, const vec3& dir, double time = 0) const {
			return 0;
		}
		//pick a random point on this hittable and return the normalized direction vector between the given point and it
		virtual const vec3 random_direction(const point3& hit, double time = 0) const {
			return vec3(0, 0, 0);
		}
		virtual shared_ptr<material> get_mat() const {
			return nullptr;
		}

		virtual bool shadow_hit(const ray& r, interval range, hit_record& record) const {
			return hit(r, range, record);
		}
};

class translate : public hittable {
	private:
		shared_ptr<hittable> translated;
		vec3 shift;
		aabb bbox;

	public:
		translate(shared_ptr<hittable> translated, const vec3& shift) : translated(translated), shift(shift) {
			bbox = translated->bounding_box() + shift;
		}

		bool hit(const ray& r, interval range, hit_record& record) const override {
			//ray is moved in opposite directions so rays that would hit the theoretical
			//shifted object hit wherever the original object is marking it as a hit
			//but the returned color data is still where the theoretical shifted object is
			//kind of like tricking the camera into hitting an object where it isn't
			ray shifted_r = ray(r.start() - shift, r.direction(), r.time());

			if (!translated->hit(shifted_r, range, record)) {
				return false;
			}

			record.hit_point += shift;
			return true;
		}

		const vec3 random_direction(const point3& hit, double time = 0) const override {
			return translated->random_direction(hit - shift, time);
		}

		double pdf(const point3& hit, const vec3& dir, double time = 0) const override {
			return translated->pdf(hit - shift,dir,time);
		}

		shared_ptr<material> get_mat() const override{
			return translated->get_mat();
		}

		aabb bounding_box() const override {
			return bbox;
		}
};

class rotate_xyz : public hittable {
	private:
		shared_ptr<hittable> rotated;
		vec3 rotation; //rotation amount in radians for each coordinate
		aabb bbox;

		//rotated basis vectors
		vec3 local_x;
		vec3 local_y;
		vec3 local_z; 

		//rotates in order of z->y->x
		const point3 forward_rotation(const point3& input) const {
			return (input[0] * local_x + input[1] * local_y + input[2] * local_z);
		}
		const point3 inverse_rotation(const point3& input) const {
			//the dot product gives the local components of the vector which you can
			//just map back to the world space to give the original unrotated vector
			return point3(dot(input, local_x), dot(input, local_y), dot(input, local_z));
		}

		void set_aabb() {
			aabb og_bbox = rotated->bounding_box();

			//get all 8 corners and rotate them
			point3 c1 = forward_rotation(point3(og_bbox.axis_interval(0).min, og_bbox.axis_interval(1).min, og_bbox.axis_interval(2).min));
			point3 c2 = forward_rotation(point3(og_bbox.axis_interval(0).max, og_bbox.axis_interval(1).min, og_bbox.axis_interval(2).min));
			point3 c3 = forward_rotation(point3(og_bbox.axis_interval(0).max, og_bbox.axis_interval(1).max, og_bbox.axis_interval(2).min));
			point3 c4 = forward_rotation(point3(og_bbox.axis_interval(0).max, og_bbox.axis_interval(1).max, og_bbox.axis_interval(2).max));
			point3 c5 = forward_rotation(point3(og_bbox.axis_interval(0).min, og_bbox.axis_interval(1).max, og_bbox.axis_interval(2).min));
			point3 c6 = forward_rotation(point3(og_bbox.axis_interval(0).min, og_bbox.axis_interval(1).max, og_bbox.axis_interval(2).max));
			point3 c7 = forward_rotation(point3(og_bbox.axis_interval(0).min, og_bbox.axis_interval(1).min, og_bbox.axis_interval(2).max));
			point3 c8 = forward_rotation(point3(og_bbox.axis_interval(0).max, og_bbox.axis_interval(1).min, og_bbox.axis_interval(2).max));
			
			double min_x = std::min({ c1[0], c2[0], c3[0], c4[0], c5[0], c6[0], c7[0], c8[0] });
			double max_x = std::max({ c1[0], c2[0], c3[0], c4[0], c5[0], c6[0], c7[0], c8[0] });
			double min_y = std::min({ c1[1], c2[1], c3[1], c4[1], c5[1], c6[1], c7[1], c8[1] });
			double max_y = std::max({ c1[1], c2[1], c3[1], c4[1], c5[1], c6[1], c7[1], c8[1] });
			double min_z = std::min({ c1[2], c2[2], c3[2], c4[2], c5[2], c6[2], c7[2], c8[2] });
			double max_z = std::max({ c1[2], c2[2], c3[2], c4[2], c5[2], c6[2], c7[2], c8[2] });

			bbox = aabb(interval(min_x, max_x), interval(min_y, max_y), interval(min_z, max_z));
		}

	public:
		rotate_xyz(shared_ptr<hittable> rotated, vec3 rotation_deg) : rotated(rotated), rotation(vec3(degrees_to_radians(rotation_deg[0]), degrees_to_radians(rotation_deg[1]), degrees_to_radians(rotation_deg[2]))) {

			//precompute trig
			double sin_x = std::sin(rotation[0]);
			double cos_x = std::cos(rotation[0]);
			double sin_y = std::sin(rotation[1]);
			double cos_y = std::cos(rotation[1]);
			double sin_z = std::sin(rotation[2]);
			double cos_z = std::cos(rotation[2]);

			//getting local x basis vector
			//rotate around z axis using xy plane
			vec3 x_rz = vec3(cos_z, sin_z, 0);
			//rotate around y axis using zx plane
			vec3 x_rzy = vec3(x_rz[0] * cos_y, x_rz[1], -x_rz[0] * sin_y);
			//finally rotate around x axis using yz plane
			local_x = unit_vector(vec3(x_rzy[0], x_rzy[1] * cos_x - x_rzy[2] * sin_x, x_rzy[2] * cos_x + x_rzy[1] * sin_x));

			//getting local y basis vector
			//rotate around z axis using xy plane
			vec3 y_rz = vec3(-sin_z, cos_z, 0);
			//rotate around y axis using zx plane
			vec3 y_rzy = vec3(y_rz[0] * cos_y, y_rz[1], -y_rz[0] * sin_y);
			//finally rotate around x axis using yz plane
			local_y = unit_vector(vec3(y_rzy[0], y_rzy[1] * cos_x - y_rzy[2] * sin_x, y_rzy[2] * cos_x + y_rzy[1] * sin_x));

			local_z = cross(local_x, local_y);

			set_aabb();
		}
		bool hit(const ray& r, interval range, hit_record& record) const override {
			ray rotated_ray = ray(inverse_rotation(r.start()), inverse_rotation(r.direction()), r.time());
			if (!rotated->hit(rotated_ray, range, record)) {
				return false;
			}

			record.hit_point = forward_rotation(record.hit_point);
			record.normal = forward_rotation(record.normal);
			return true;
		}
		const vec3 random_direction(const point3& hit, double time = 0) const override {
			return forward_rotation(rotated->random_direction(inverse_rotation(hit), time));
		}

		double pdf(const point3& hit, const vec3& dir, double time = 0) const override {
			return rotated->pdf(inverse_rotation(hit), inverse_rotation(dir), time);
		}

		shared_ptr<material> get_mat() const override {
			return rotated->get_mat();
		}

		aabb bounding_box() const override {
			return bbox;
		}
};
