#pragma once
#include "hittable.h"
#include "rtgeneral.h"
#include "hittable_list.h"

class ellipsoid : public hittable {
    public:

        //static sphere
        ellipsoid(const point3& l, const vec3& squish, shared_ptr<material> mat) : location(l, vec3(0,0,0)), squish(squish), mat(mat) {
            //since radius is 1 squish is is the corner vector already
            bbox = aabb(l - squish, l + squish);
        }
        //moving sphere
        ellipsoid(const point3& l1, const point3& l2, const vec3& squish, shared_ptr<material> mat) : location(l1, l2-l1), squish(squish), mat(mat) {
            aabb bbox1 = aabb(l1 - squish, l1 + squish);
            aabb bbox2 = aabb(l2 - squish, l2 + squish);
            bbox = aabb(bbox1, bbox2);
        }



        bool hit(const ray& r_in, interval range, hit_record& record) const override {
        
            //transformed ray
            ray r = ray(r_in.start() / squish, r_in.direction() / squish, r_in.time());

            point3 world_location = location.at(r.time());
            point3 current_location = world_location/squish;
            point3 ray_origin = r.start();
            vec3 ray_dir = r.direction();
            vec3 cq = (current_location - ray_origin);
            double a = ray_dir.length_squared();
            double h = dot(ray_dir, cq);
            double c = cq.length_squared() - 1;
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
            record.hit_point = r_in.at(root);

            //calculate gradient for normal
            double n_x = (2*(record.hit_point[0] - world_location[0])) / (squish[0] * squish[0]);
            double n_y = (2*(record.hit_point[1] - world_location[1])) / (squish[1] * squish[1]);
            double n_z = (2*(record.hit_point[2] - world_location[2])) / (squish[2] * squish[2]);

            record.normal = unit_vector(vec3(n_x,n_y,n_z));
            get_uv(record.normal, record.u, record.v);
            record.set_face_normal(r_in, record.normal);
            record.mat = mat;
            return true;
        }
        shared_ptr<material> get_mat() const override {
            return mat;
        }
        const vec3 random_direction(const point3& hit, double time = 0) const override {
            return (random_unit_vector() * squish + location.at(time))-hit;
        }
        double pdf(const point3& hit, const vec3& dir, double time = 0) const override {
            hit_record rec;
            if (!this->hit(ray(hit, dir, time), interval(0.0001, INFINITY), rec)) {
                return 0.0;
            }

            
            point3 center = location.at(time);
            //turn the point on the ellipsoid it hits onto a unit vector
            point3 e_hit = (rec.hit_point - center) / squish;

            //how much the ellipsoid's squish affects the area around the hit point
            //since random_direction() doesn't uniformly randomly select, each point's pdf needs to be weighted by
            //how likely it could have been so the "jacobian" (which is how much the volume is stretched) is used
            //not every point is stretched by the same amount though, points towards the X pole are less affected by
            //the x stretch so using e_hit/squish.length() makes it so the correct parts are weighted
            double local_area = (squish[0] * squish[1] * squish[2]) * (e_hit / squish).length();

            //scale the unit sphere's area pdf (1/4PI) by this local area
            double area_pdf = 1 / (4 * PI * local_area);

            //convert to solid angle using the area to solid angle pdf formula
            double solid_angle_pdf = (area_pdf * (hit - rec.hit_point).length_squared()) / std::fabs(dot(dir, rec.normal));
            return solid_angle_pdf;
        }
        aabb bounding_box() const override {
            return bbox;
        }

    private:
        ray location;
        vec3 squish;
        shared_ptr<material> mat;
        aabb bbox;
        //references to u and v are passed in so the function can update the hit record
        static void get_uv(const vec3& hit, double& u, double& v) {
            //uses normal as normal represents the hit point located at the center and on a unit sphere
            double theta = std::acos(hit[1]);
            //negative z since it needs to be flipped as phi starts from -X
            double phi = std::atan2(-hit[2], hit[0]) + PI;
            u = theta / PI;
            v = phi / (PI * 2);
        }
};

inline shared_ptr<hittable> blob(const point3& location, double radius, int ellipsoid_count, double spikiness, shared_ptr<material> mat) {
    shared_ptr<hittable_list> ellipsoids = make_shared<hittable_list>();

    double sqrt_spiky = sqrt(spikiness);
    double spiky_denominator = 1 / sqrt_spiky;
    
    //ellipsoids->add(make_shared<ellipsoid>(point3(0,0,0), radius * vec3(random_double(0.7, 1), random_double(0.7, 1), random_double(0.7, 1)), mat));
    for (int i = 0; i < ellipsoid_count; i++) {
        double y_stretch = sqrt_spiky * random_double(0.5, 0.7);
        vec3 random_stretch = vec3(random_double(0.1,0.15)*spiky_denominator, y_stretch, random_double(0.01,0.1)*spiky_denominator) * radius;
        vec3 random_rotation = vec3(normal_random_double(0, 359), normal_random_double(0, 359), normal_random_double(0, 359));
        shared_ptr<hittable> current_ellipsoid = make_shared<ellipsoid>(vec3(0, random_double(0.05,0.15)*y_stretch*radius, 0), random_stretch, mat);
        current_ellipsoid = make_shared<rotate_xyz>(current_ellipsoid, random_rotation);
        ellipsoids->add(current_ellipsoid);
    }
    shared_ptr<hittable> moved_ellipsoids = make_shared<translate>(ellipsoids, location);
    return moved_ellipsoids;
}

