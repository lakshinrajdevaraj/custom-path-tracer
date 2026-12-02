#pragma once
#include "hittable.h"
#include "rtgeneral.h"
#include "material.h"
#include <vector>

class hittable_list : public hittable {
	public:
		std::vector<shared_ptr<hittable>> objects;
		shared_ptr<hittable_list> lights;
		hittable_list() {}
		hittable_list(shared_ptr<hittable> object) { add(object); }
		
		void add(shared_ptr<hittable> obj) {
			objects.push_back(obj);
			//extends the current bbox with the new object's
			bbox = aabb(bbox, obj->bounding_box());
		}
		void clear() {
			objects.clear();
		}
		bool hit(const ray& r, interval range, hit_record& rec) const override {
			hit_record temp_rec;
			bool hit_something = false;
			double closest_t = range.max;

			//cycles through all objects in scene and stores data of closest
			for (const shared_ptr<hittable>& obj : objects) {
				if (obj->hit(r, interval(range.min, closest_t), temp_rec)) { // -> dereferences since obj just stores a mem address
					hit_something = true;
					closest_t = temp_rec.t;
					rec = temp_rec;
				}
			}
			return hit_something;
		}
		aabb bounding_box() const override { return bbox; }

		double pdf(const point3& hit, const vec3& dir, double time = 0) const override {
			double sum = 0;
			for (const shared_ptr<hittable>& obj : objects) {
				sum += obj->pdf(hit, dir, time);
			}
			return sum / objects.size();
		}

		const vec3 random_direction(const point3& hit, double time = 0) const override {
			if (objects.size() == 0) {
				return -hit;
			}
			return objects[random_int(0, objects.size() - 1)]->random_direction(hit, time);
		}
		

		void sort_lights() {
			lights = make_shared<hittable_list>();
			for (const shared_ptr<hittable>& obj : objects) {
				shared_ptr<material> mat = obj->get_mat();
				if (mat != nullptr && mat->is_emissive()) {
					lights->add(obj);
				}
			}
		}

		bool shadow_hit(const ray& r, interval range, hit_record& rec) const override {

			hit_record temp_rec;
			//cycles through all objects in scene and immediately terminates after hitting any object
			for (const shared_ptr<hittable>& obj : objects) {
				if (obj->shadow_hit(r, interval(range.min, range.max), temp_rec)) { // -> dereferences since obj just stores a mem address
					rec = temp_rec;
					return true;
				}
			}
			return false;
		}
	private:
		aabb bbox = { point3(0,0,0),point3(0,0,0) };
		
};