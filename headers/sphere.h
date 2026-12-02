#pragma once
#include "hittable.h"
#include "rtgeneral.h"

class sphere : public hittable {
	public:

        //static sphere
		sphere(const point3& l, double r, shared_ptr<material> mat) : location(ray(l,vec3(0,0,0))), radius(std::fmax(0,r)), mat(mat) {

            vec3 corner_vector = vec3(radius, radius, radius);
            bbox = aabb(l - corner_vector, l + corner_vector);

        } 

        //moving sphere
        sphere(const point3& l1, const point3& l2, double r, shared_ptr<material> mat) : location(ray(l1, l2-l1)), radius(std::fmax(0, r)), mat(mat) {

            vec3 corner_vector = vec3(radius, radius, radius);
            aabb box1(l1 - corner_vector, l1 + corner_vector);
            aabb box2(l2 - corner_vector, l2 + corner_vector);

            bbox = aabb(box1, box2);
        }

		bool hit(const ray& r, interval range, hit_record& record) const override {
            const point3& current_location = location.at(r.time());
            const point3& ray_origin = r.start();
            const vec3& ray_dir = r.direction();
            const vec3& cq = (current_location - ray_origin);
            double a = ray_dir.length_squared();
            double h = dot(ray_dir, cq);
            double c = cq.length_squared() - (radius * radius);
            double discriminant = (h * h) - (a * c);

            if (discriminant < 0) {
                return false;
            }

            double discriminant_root = std::sqrt(discriminant);
            //checks if the zeroes are in range, evaluates closest first
            double root = (h - discriminant_root) / a;
            if (!range.contains(root)) {
                root = (h + discriminant_root) / a;
                if (!range.contains(root)) {
                    return false;
                }
            }
            //update hit record
            record.t = root;
            record.hit_point = r.at(root);
            record.normal = (record.hit_point - current_location)/radius;
            get_uv(record.normal, record.u, record.v);
            record.set_face_normal(r, record.normal);
            record.mat = mat;
            return true;
		}
        aabb bounding_box() const override {
            return bbox;
        }
        //random point on the circular region of the sphere visible to the hit point
        const vec3 random_direction(const point3& hit, double t) const override {

            vec3 center_vector = location.at(t) - hit;
            vec3 unit_rand = random_on_cap(radius, center_vector.length_squared());

            //local coords to convert unit_rand into something correlating to this sphere
            vec3 w = unit_vector(center_vector);
            vec3 u = unit_vector(cross(w, (std::fabs(w[1]) > 0.9) ? vec3(1,0,0) : vec3(0, 1, 0)));
            vec3 v = cross(w, u);

            return (unit_rand[0] * u) + (unit_rand[1] * v) + (unit_rand[2] * w);
        }
        double pdf(const point3& hit, const vec3& dir, double time = 0)  const override {
            hit_record rec; 

            //check if it actually can hit
            if (!this->hit(ray(hit, dir, time), interval(0.0001, INFINITY), rec)) {
                return 0.0;
            }
            double dist_squared = (location.at(time) - hit).length_squared();
            double h = 1 - std::sqrt(1 - (radius * radius) / dist_squared);

            //area of the cap the random vectors were created from, divided by 1 for probability density
            return 1 / (2 * PI * h);
        }
        shared_ptr<material> get_mat() const override {
            return mat;
        }
    private:
        ray location;
        double radius;
        shared_ptr<material> mat;
        aabb bbox;

        //references to u and v are passed in so the function can update the hit record
        static void get_uv(const vec3& hit, double& u, double& v)  {
            //uses normal as normal represents the hit point located at the center and on a unit sphere
            double theta = std::acos(hit[1]);
            //negative z since it needs to be flipped as phi starts from -X
            double phi = std::atan2(-hit[2], hit[0]) + PI;
            u = theta / PI;
            v = phi / (PI * 2);
        }
};

inline shared_ptr<hittable> archimedes_spiral(const point3& location, double spacing, double revolutions, double step_size, double sphere_probability, double sphere_size, shared_ptr<material> mat) {
    shared_ptr<hittable_list> spheres = make_shared<hittable_list>();
    //perlin n;

    double max_theta = revolutions * 2 * PI;
    double inv_max_theta_denom = (1 / max_theta);
    double frequency = 0.5;

    for (double theta = 0; theta < max_theta; theta += step_size) {
        if (random_double() > sphere_probability) {
            continue;
        }
        double t = (1 - theta * inv_max_theta_denom);
        t = std::pow(t, 0.2);
        t = (t * t) * (3 - (2 * t));
        double scaled_size = sphere_size * t * (normal_random_double(0.85,1.15));
        double radius = theta * spacing;
        double z = radius * std::cos(theta);
        double x = radius * std::sin(theta);
        point3 sphere_location = vec3(x, 0, z);
        
        vec3 offset = vec3(normal_random_double(), normal_random_double(), normal_random_double());

        //vec3 offset = vec3(n.noise(sphere_location*frequency), n.noise((sphere_location + vec3(39.1, 67.4, 9.3))*frequency), n.noise((sphere_location + vec3(102.7, 62.4, 31.8)))*frequency);

        shared_ptr<hittable> current_spheres = make_shared<sphere>(sphere_location + offset*step_size, scaled_size, mat);
        spheres->add(current_spheres);
    }
    shared_ptr<hittable> moved_spheres = make_shared<translate>(spheres, location);
    return moved_spheres;
}
inline shared_ptr<hittable> logarithmic_spiral(const point3& location, double growth_rate, double min_radius, double revolutions, double step_size, double sphere_probability, double sphere_size, shared_ptr<material> mat) {
    shared_ptr<hittable_list> spheres = make_shared<hittable_list>();
    //perlin n;

    double max_theta = revolutions * 2 * PI;
    double inv_max_theta_denom = (1 / max_theta);
    double frequency = 0.5;

    for (double theta = 0; theta < max_theta; theta += step_size) {
        if (random_double() > sphere_probability) {
            continue;
        }
        double t = (1 - theta * inv_max_theta_denom);
        t = std::pow(t, 0.2);
        t = (t * t) * (3 - (2 * t));
        double scaled_size = sphere_size * t * (normal_random_double(0.85, 1.15));
        double radius = std::exp(growth_rate*theta)*min_radius;
        double z = radius * std::cos(theta);
        double x = radius * std::sin(theta);
        point3 sphere_location = vec3(x, 0, z);

        vec3 offset = vec3(normal_random_double(), normal_random_double(), normal_random_double());

        //vec3 offset = vec3(n.noise(sphere_location*frequency), n.noise((sphere_location + vec3(39.1, 67.4, 9.3))*frequency), n.noise((sphere_location + vec3(102.7, 62.4, 31.8)))*frequency);

        shared_ptr<hittable> current_spheres = make_shared<sphere>(sphere_location + offset * 0.01, scaled_size, mat);
        spheres->add(current_spheres);
    }
    shared_ptr<hittable> moved_spheres = make_shared<translate>(spheres, location);
    return moved_spheres;
}