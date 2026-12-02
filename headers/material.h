#pragma once
#include "rtgeneral.h"
#include "texture.h"
#include "hittable.h"

class material {
	public:
		virtual ~material() = default;
		//if the material isn't a light it adds nothing to the color value
		virtual color emit(double u, double v, const point3& hit) const {
			return color(0, 0, 0);
		}
		virtual bool scatter(const ray& r_in, const hit_record& rec, color& absorption, ray& scattered) const {
			return false;
		}
		virtual bool is_specular() const {
			return true;
		}
		virtual bool is_emissive() const {
			return false;
		}
		//isotropics calculate direct light differently from lambertians so an individual method is needed
		virtual color direct_light_denominator(const hit_record& rec, const vec3& light_dir) const {
			return color(0, 0, 0);
		}
};

class lambertian : public material {
	
	public:
		lambertian(const color& alb) : tex(make_shared<solid_color>(alb)) {}
		lambertian(shared_ptr<texture> tex) : tex(tex){}

		bool scatter(const ray& r_in, const hit_record& rec, color& absorption, ray& scattered) const override {
			vec3 scatter_direction = unit_vector(rec.normal + random_unit_vector());
			absorption = tex->value(rec.u, rec.v, rec.hit_point);

			//defaults to normal if random vector is directly opposite normal
			if (scatter_direction.near_zero()) {
				scatter_direction = rec.normal;
			}
			scattered = ray(rec.hit_point, scatter_direction, r_in.time());
			return true;
		}
		bool is_specular() const override {
			return false;
		}
		color direct_light_denominator(const hit_record& rec, const vec3& light_dir) const override {
			double cos = dot(rec.normal, light_dir);
			return (tex->value(rec.u, rec.v, rec.hit_point) / PI) * cos;
		}
	private:
		shared_ptr<texture> tex;
};
class metal : public material {

public:
	metal(shared_ptr<texture> tex, double f) : tex(tex), fuzz(f) {}
	metal(const color& col, double f) : tex(make_shared<solid_color>(col)), fuzz(f) {}

	bool scatter(const ray& r_in, const hit_record& rec, color& absorption, ray& scattered) const override {
		vec3 reflected = reflect(r_in.direction(), rec.normal);
		vec3 scatter_direction = unit_vector(unit_vector(reflected) + fuzz*random_unit_vector());
		absorption = tex->value(rec.u,rec.v,rec.hit_point);
		scattered = ray(rec.hit_point, scatter_direction, r_in.time());
		return (dot(scatter_direction, rec.normal) > 0);
	}
private:
	shared_ptr<texture> tex;
	double fuzz;
};

class iridescent_metal : public material {

public:
	//frequency is amount of rings, phase is how far colors are shifted
	iridescent_metal(const color& alb, double fuzz, const vec3& freq, const vec3& phase) : albedo(alb), fuzz(fuzz), frequency(freq), phase(phase) {}

	bool scatter(const ray& r_in, const hit_record& rec, color& absorption, ray& scattered) const override {
		
		vec3 reflected = reflect(r_in.direction(), rec.normal);
		vec3 scatter_direction = unit_vector(unit_vector(reflected) + fuzz * random_unit_vector());
		scattered = ray(rec.hit_point, scatter_direction, r_in.time());

		vec3 unit_r_in = unit_vector(r_in.direction());
		double cos_theta = -(dot(unit_r_in, rec.normal));

		// uses quilez's cosine palette equation
		double red = 0.5 * std::cos((2 * PI) * cos_theta * frequency[0] + phase[0]) + 0.5;
		double green = 0.5 * std::cos((2 * PI) * cos_theta * frequency[0] + phase[1]) + 0.5;
		double blue = 0.5 * std::cos((2 * PI) * cos_theta * frequency[0] + phase[2]) + 0.5;

		double edge = 1 - cos_theta;
		edge = std::pow(edge, 2.5);
		color irid = color(red, green, blue);

		absorption = (1-cos_theta) * albedo + edge * (irid);
		return (dot(scatter_direction, rec.normal) > 0);
	}
private:
	color albedo;
	color phase;
	color frequency;
	double fuzz;
};



class dielectric : public material {

public:
	dielectric(double r) : refraction(r) {}

	bool scatter(const ray& r_in, const hit_record& rec, color& absorption, ray& scattered) const override {
		absorption = color(1, 1, 1);

		// if front facing, air(1) -> glass (refraction); if not front fracing, glass (refraction) -> air(1)
		double ri = rec.front_face ? 1 / refraction : refraction;

		vec3 unit_in = unit_vector(r_in.direction());
		double cos_theta = std::fmin(dot(-unit_in, rec.normal), 1.0);
		double sin_theta = std::sqrt(1 - cos_theta * cos_theta);

		vec3 direction;
		if (sin_theta * ri > 1.0 || reflectance(cos_theta, ri) > random_double()) {
			direction = reflect(unit_in, rec.normal);
		}
		else {
			direction = refract(unit_in, rec.normal, ri);
		}

		direction = unit_vector(direction);
		scattered = ray(rec.hit_point, direction, r_in.time());
		return true;
	}
private:
	double refraction;

	static double reflectance(double cosine, double ri) {
		//assumes light is coming from air
		double r0 = (1 - ri) / (1 + ri);
		r0 = r0 * r0;

		return r0 + (1 - r0) * std::pow(1 - cosine, 5);
	}
};

class diffuse_light : public material {
	private:
		shared_ptr<texture> tex;
	public: 
		diffuse_light(const color& col) : tex(make_shared<solid_color>(col)) {}
		diffuse_light(shared_ptr<texture> tex) : tex(tex) {}

		//takes u v because textures require it
		color emit(double u, double v, const point3& hit) const override {
			return tex->value(u, v, hit);
		}
		bool is_emissive() const override {
			return true;
		}
};

class isotropic : public material {
	private:
		shared_ptr<texture> tex;
	public:

		isotropic(const color& col) : tex(make_shared<solid_color>(col)) {}
		isotropic(shared_ptr<texture> tex) : tex(tex) {}
		bool scatter(const ray& r_in, const hit_record& rec, color& absorption, ray& scattered) const override {
			scattered = ray(rec.hit_point, random_unit_vector(), r_in.time());
			absorption = tex->value(rec.u, rec.v, rec.hit_point);
			return true;
		}
		bool is_specular() const override {
			return false;
		}
		color direct_light_denominator(const hit_record& rec, const vec3& light_dir) const override {
			return (tex->value(rec.u, rec.v, rec.hit_point) / (4 * PI));
		}
};

class metalheart_liquid : public material {
	private:
		shared_ptr<texture> tex;
		perlin noise;
		double frequency; //how packed together the noise is
		vec3 stretch; //how aggressively the valleys and peaks stretch across the sphere
		double warp_frequency; //how much the neighboring points are shifted
		double warp_strength; //how much that shift affects
		double bump_strength; //how much the normals are altered when reflecting
		double fuzz; //same as metal material
		
		//twist and stretch the points sampled for the gradient
		vec3 warp_samples(point3 p) const {
			//an arbitrary vec3 is added to y and z just so they aren't all the same number
			vec3 offset = vec3(noise.noise(p * warp_frequency), noise.noise(p * warp_frequency + vec3(39.1, 67.4, 9.3)), noise.noise(p * warp_frequency + vec3(102.7, 62.4, 31.8)));
			return p + offset * warp_strength; //the higher the warp strength is the more the offset pushes p
		}

		//messes with the smooth noise to make it more jarring
		double cos_noise(point3 p) const {
			//return std::abs(std::cos(noise.noise(p) * 2 * PI));
			double cosine = std::cos(noise.noise(p) * 2 * PI);
			return cosine * cosine;
		}

		vec3 shift_normal(const hit_record& rec) const {
			double h = 0.00001;

			point3 stretched_point = rec.hit_point * stretch * frequency;

			//approximate partial derivatives to get the gradient to find where noise grows greatest
			double dx = (cos_noise(warp_samples(stretched_point + vec3(h, 0, 0))) - cos_noise(warp_samples(stretched_point - vec3(h, 0, 0)))) / (2*h);
			double dy = (cos_noise(warp_samples(stretched_point + vec3(0, h, 0))) - cos_noise(warp_samples(stretched_point - vec3(0, h, 0)))) / (2 * h);
			double dz = (cos_noise(warp_samples(stretched_point + vec3(0, 0, h))) - cos_noise(warp_samples(stretched_point - vec3(0, 0, h)))) / (2 * h);
				
			vec3 gradient = vec3(dx, dy, dz);
			//dot product gives the component that points out of the sphere which is then subtracted from gradient to
			//give just the parallel part
			vec3 gradient_tangent = gradient - (rec.normal) * dot(rec.normal, gradient);
			vec3 shifted_normal = rec.normal - gradient_tangent*bump_strength; //shifts the normal to point in the opposite direction of the gradient, bump strength controls how much
			return unit_vector(shifted_normal);
		}

	public:
		metalheart_liquid(shared_ptr<texture> tex, double frequency, const vec3& stretch, double warp_frequency, double warp_strength, double bump_strength, double fuzz) : tex(tex), frequency(frequency), stretch(stretch), warp_frequency(warp_frequency), warp_strength(warp_strength), bump_strength(bump_strength), fuzz(fuzz) {}
		metalheart_liquid(const color& col, double frequency, const vec3& stretch, double warp_frequency, double warp_strength, double bump_strength, double fuzz) : tex(make_shared<solid_color>(col)), frequency(frequency), stretch(stretch), warp_frequency(warp_frequency), warp_strength(warp_strength), bump_strength(bump_strength), fuzz(fuzz) {}
		bool scatter(const ray& r_in, const hit_record& rec, color& absorption, ray& scattered) const override {
			vec3 shifted_normal = shift_normal(rec);
			//if the shifted normal is bumped opposite the ray, use the normal
			if (dot(shifted_normal, r_in.direction()) >= 0) {
				shifted_normal = rec.normal;
			}
			vec3 reflected = reflect(r_in.direction(), shifted_normal);
			//if the reflection ends up pointing inside the sphere use regular reflection
			if (dot(reflected, rec.normal) <= 0) {
				reflected = reflect(r_in.direction(), rec.normal);
			}
			vec3 scatter_direction = unit_vector(unit_vector(reflected) + fuzz * random_unit_vector());
			absorption = tex->value(rec.u, rec.v, rec.hit_point);
			scattered = ray(rec.hit_point, scatter_direction, r_in.time());
			return (dot(scatter_direction, rec.normal) > 0);
		}
};
class metalheart_light : public material {
	private:
		shared_ptr<texture> albedo;
		shared_ptr<texture> emittance;
	public:
		metalheart_light(const color& albedo, const color& emittance) : albedo(make_shared<solid_color>(albedo)), emittance(make_shared<solid_color>(emittance)) {}
		metalheart_light(shared_ptr<texture> albedo, shared_ptr<texture> emittance) : albedo(albedo), emittance(emittance) {}

		bool scatter(const ray& r_in, const hit_record& rec, color& absorption, ray& scattered) const override {
			vec3 reflected = reflect(r_in.direction(), rec.normal);
			vec3 scatter_direction = unit_vector(reflected);
			absorption = albedo->value(rec.u, rec.v, rec.hit_point);
			scattered = ray(rec.hit_point, scatter_direction, r_in.time());
			return (dot(scatter_direction, rec.normal) > 0);
		}

		color emit(double u, double v, const point3& hit) const override {
			return emittance->value(u, v, hit);
		}
		bool is_emissive() const override {
			return true;
		}
};
