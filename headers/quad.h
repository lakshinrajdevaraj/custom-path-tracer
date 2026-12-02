#pragma once
#include "hittable.h"

class quad : public hittable {
	private:
		point3 Q;
		vec3 u; // goes side
		vec3 v; // goes up
		shared_ptr<material> mat;
		aabb bbox;
		// in standard equation of a plane Ax+By+Cz = D, the normal is (A,B,C)
		vec3 normal;
		//when the normal is a unit vector (which it is here), D is the distance from the origin
		double D;

		//a vector specifically made so that it becomes 1 when dotted with u cross v
		//this makes it easier to find the local coordinates of the intersection point
		vec3 w;

		double area;

		void set_bbox() {
			//use both sets of corners in case 
			aabb corners1 = aabb(Q, Q + u + v); // bottom left and top right vertices
			aabb corners2 = aabb(Q + u, Q + v); // bottom right and top left

			bbox = aabb(corners1, corners2);
		}
	public:
		quad(const point3& Q, const vec3& u, const vec3& v, shared_ptr<material> mat) : Q(Q), u(u), v(v), mat(mat) {
			set_bbox();

			//normal is perpendicular to plane and cross product of u & v will give a perpendicular vector
			vec3 n = cross(u, v); //unnormalized normal
			normal = unit_vector(n);
			//the dot product of the normal vector and a point must equal D in the standard eq for a plane
			// since Q is known to be on the plane, taking the dot product of it and the normal would give D
			D = dot(Q, normal);
			
			w = n / dot(n, n);

			//magnitude of the cross product is the parallelogram formed between them
			area = cross(u, v).length();

		}
		bool hit(const ray& r, interval range, hit_record& record) const override {

			double denominator = dot(r.direction(), normal);

			//if the ray and normal are perpendicular, the ray is parallel to the plane
			//dot product of perpendicular vectors is 0, can't divide by 0 so there is no valid intersection
			if (std::fabs(denominator) < 1e-8) {
				return false;
			}

			double t = (D - (dot(r.start(), normal)))/denominator;

			if (!range.contains(t)) {
				return false;
			}

			point3 hit_point = r.at(t);
			//local point relative to Q
			point3 p = hit_point - Q;

			// alpha multiplied with u gives the horizontal location of the hit point on the plane
			double alpha = dot(w, cross(p, v));

			// beta multiplied with u gives the horizontal location of the hit point on the plane
			double beta = dot(w, cross(u, p));

			if (!is_inside(alpha, beta, record)) {
				return false;
			}

			record.normal = normal;
			record.set_face_normal(r, normal);
			record.mat = mat;
			record.t = t;
			record.hit_point = hit_point;

			return true;
		}
		
		aabb bounding_box() const override {
			return bbox;
		}

		double pdf(const point3& hit, const vec3& dir, double time = 0) const override {
			hit_record rec;
			if (!this->hit(ray(hit, dir), interval(0.0001, INFINITY), rec)) {
				return 0;
			}

			double dist_squared = rec.t * rec.t * dir.length_squared();

			//dot product between the normal and the direction tells how much they face towards each other
			double tilt = std::fabs(dot(unit_vector(dir), rec.normal));

			return dist_squared / (area * tilt);
		}

		const vec3 random_direction(const point3& hit, double time = 0) const override {
			return (Q + v * random_double() + u * random_double()) - hit;
		}
		shared_ptr<material> get_mat() const override {
			return mat;
		}

		//virtual so this method can be overrided for other 2d shapes as this is specifically for quads
		virtual bool is_inside(double a, double b, hit_record& record) const {
			interval bounds = interval(0, 1);

			if  (!bounds.contains(a) || !bounds.contains(b)) {
				return false;
			}

			record.u = a;
			record.v = b;
			return true; 
		}
};

// a and b are any 2 opposite vertices
inline shared_ptr<hittable_list> box(const point3& a, const point3& b, shared_ptr<material> mat) {
	
	shared_ptr<hittable_list> sides = make_shared<hittable_list>();

	//takes any opposite points and specifically turns them into to top right and bottom left vertices
	//if a and b are collinear this will not work
	point3 min = point3(std::fmin(a[0], b[0]), std::fmin(a[1], b[1]), std::fmin(a[2], b[2]));
	point3 max = point3(std::fmax(a[0], b[0]), std::fmax(a[1], b[1]), std::fmax(a[2], b[2]));

	//these will be u and v for each quad
	vec3 side_x = vec3(max[0] - min[0],0,0);
	vec3 side_y = vec3(0,max[1] - min[1],0);
	vec3 side_z = vec3(0, 0, max[2] - min[2]);

	sides->add(make_shared<quad>(point3(min[0], min[1], max[2]), side_y, -side_z, mat)); //left
	sides->add(make_shared<quad>(point3(max[0], min[1], min[2]), side_y, side_z, mat)); //right
	sides->add(make_shared<quad>(point3(max[0], min[1], max[2]), side_y, -side_x, mat)); //front
	sides->add(make_shared<quad>(point3(min[0], min[1], min[2]), side_y, side_x, mat)); //back
	sides->add(make_shared<quad>(point3(max[0], max[1], max[2]), -side_z, -side_x, mat)); //top
	sides->add(make_shared<quad>(point3(max[0], min[1], max[2]), -side_x, -side_z, mat)); //bottom

	return sides;
}