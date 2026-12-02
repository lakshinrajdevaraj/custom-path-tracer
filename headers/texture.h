#pragma once
#include "rt_image.h"
#include "perlin.h"

class texture {
	public:
		virtual ~texture() = default;
		virtual color value(double u, double v, const point3& hit) const = 0;
};

class solid_color : public texture {
	private:
		color albedo;
	public:
		solid_color(const color& col) : albedo(col) {}
		solid_color(double r, double g, double b) : albedo(color(r, g, b)){}

		color value(double u, double v, const point3& hit) const override {
			return albedo;
		}
};
class checker_texture : public texture {
	private:
		double div_scale;
		shared_ptr<texture> even;
		shared_ptr<texture> odd;
	public:
		checker_texture(double scale, shared_ptr<texture> even, shared_ptr<texture> odd) : div_scale(1/scale), even(even), odd(odd){}
		checker_texture(double scale, const color& c1, const color& c2) : div_scale(1 / scale), even(make_shared<solid_color>(c1)), odd(make_shared<solid_color>(c2)) {}

		color value(double u, double v, const point3& hit) const override {
			//divides by scale to see how many checker units fit in the point and floors to make it a discrete grid
			int discrete_x = (int)(std::floor(div_scale * hit[0]));
			int discrete_y = (int)(std::floor(div_scale * hit[1]));
			int discrete_z = (int)(std::floor(div_scale * hit[2]));

			//when summing up coordinates of each discrete point in a grid, all odds and evens are diagonal to each other

			return ((discrete_x + discrete_y + discrete_z) % 2 == 0) ? even->value(u, v, hit) : odd->value(u, v, hit);

		}
};
class image_texture : public texture{
	private:
		rt_image img;
	public:
		image_texture(const char* file_name) : img(file_name) {}

		color value(double u, double v, const point3& hit) const override {
			if (img.height() <= 0) {
				return color(0, 1, 1);
			}
			interval normalize_clamp = interval(0, 1);
			u = normalize_clamp.clamp(u);
			v = 1 - normalize_clamp.clamp(v); //v needs to be flipped since images are read top to bottom

			double i = u * img.width();
			double j = v * img.height();

			//bilinear interpolation
			int floor_i = int(floor(i));
			int floor_j = int(floor(j));
			int ceil_i = floor_i + 1;
			int ceil_j = floor_j + 1;

			const unsigned char* pixel1 = img.pixel_data(floor_i, floor_j);
			const unsigned char* pixel2 = img.pixel_data(ceil_i, floor_j);
			const unsigned char* pixel3 = img.pixel_data(floor_i, ceil_j);
			const unsigned char* pixel4 = img.pixel_data(ceil_i, ceil_j);

			double weight[2] = { i - floor_i, j - floor_j };

			color color1 = color(pixel1[0], pixel1[1], pixel1[2]);
			color color2 = color(pixel2[0], pixel2[1], pixel2[2]);
			color color3 = color(pixel3[0], pixel3[1], pixel3[2]);
			color color4 = color(pixel4[0], pixel4[1], pixel4[2]);

			color interpol_1 = (1 - weight[0]) * color1 + (weight[0]) * color2;
			color interpol_2 = (1 - weight[0]) * color3 + (weight[0]) * color4;

			double color_div = 1.0 / 255;
			return (color_div * ((1 - weight[1]) * interpol_1 + (weight[1]) * interpol_2));
		}
};
class noise_texture : public texture {
	private:
		perlin n;
		//the scale determines how divided the tiles are, higher scale means it passes discrete values quicker leading to more tiles
		double scale;
	public:
		noise_texture(double scale) : scale(scale){}

		color value(double u, double v, const point3& hit) const override {
			 
			return color(1, 1, 1) * ((n.noise(hit*scale))+1)*0.5;
		}
};
class chrome_texture : public texture {
private:
	perlin n;
	double scale;
	color dark;
	color bright;
	color accent;

public:
	chrome_texture(double scale, const color& dark, const color& bright, const color& accent) : scale(scale), dark(dark), bright(bright), accent(accent)  {}

	color color_ramp(double t) const {
		//interpolate from bright to dark
		color linear_color = dark * (1 - t) + bright * (t);
		//normal curve spiking tightly at 0.5
		double normal_t = std::exp(-((t - 0.5) * (t - 0.5)) / 0.015);
		//if t ends up being close to 0.5, it is closer to 1 so the accent is weighted higher otherwise,
		//because of the tightness of the normal curve it would be strictly wherever it was on the original linear color
		return (1 - normal_t) * linear_color + accent * normal_t;
	}

	color value(double u, double v, const point3& hit) const override {
		point3 stretched_hit = hit * vec3(n.noise(hit), n.noise(hit + vec3(39.1, 67.4, 9.3)), n.noise(hit + vec3(102.7, 62.4, 31.8)));
		double x = n.noise(hit * scale);
		//double t = n.turbulence(hit * scale*2, 5);
		double triangle_wave = ((std::asin(std::cos(4 * PI * x)) / PI) + 0.5);
		double distorted_noise = 1 - triangle_wave*triangle_wave*triangle_wave;
		distorted_noise = interval(0, 1).clamp(distorted_noise);
		return color_ramp(distorted_noise);

		
		//return color(0.4, 0.3, 1) * y;
		//return color(0.4, 0.3, 1) * (x*5 - std::floor(x*5));
		//return color(0.4, 0.3, 1) * std::abs(std::cos(x * 8 * PI));
	}
};
