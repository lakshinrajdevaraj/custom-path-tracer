#pragma once

class perlin {
	private:
		static const int point_count = 256;
		vec3 randvec[point_count];
		//these serve to pick out a random value from randvec
		int shuffle_x[point_count];
		int shuffle_y[point_count];
		int shuffle_z[point_count];


		//fills array with 256 unique ascending values from 0-255 and passes into shuffle
		//a is out parameter
		static void populate(int* a) {
			for (int i = 0; i < point_count;i++) {
				a[i] = i;
			}
			shuffle(a, point_count);
		}
		static void shuffle(int* a, int range) {
			//counts down the array and swaps it with a random later element, shuffling it
			for (int i = range - 1; i > 0; i--) {
				int rand_index = random_int(0, i);
				int temp = a[rand_index];
				a[rand_index] = a[i];
				a[i] = temp;
			}
		}
		static double lerp(double min, double max, double weight) {
			return ((1 - weight) * min + (weight)*max);
		}
		static double trilerp(double c[2][2][2], double dx, double dy, double dz) {
			double l1 = lerp(c[0][1][0], c[1][1][0], dx);
			double l2 = lerp(c[0][0][0], c[1][0][0], dx);
			double l3 = lerp(c[0][0][1], c[1][0][1], dx);
			double l4 = lerp(c[0][1][1], c[1][1][1], dx);

			double l5 = lerp(l2, l1, dy);
			double l6 = lerp(l3, l4, dy);


			return lerp(l5, l6, dz);
		}


	public:
		perlin() {
			//fill randvec with random vectors ranging from -1 to 1
			for (int i = 0; i < point_count; i++) {
				randvec[i] = unit_vector(vec3::random(-1,1));
			}
			populate(shuffle_x);
			populate(shuffle_y);
			populate(shuffle_z);
		}
		//generates a random value based on the coordinates of the point
		double noise(const point3& p) const {

			int fx = (int) std::floor(p[0]);
			int fy = (int) std::floor(p[1]);
			int fz = (int) std::floor(p[2]);
			
			//raw difference from each corner
			double dx = p[0] - fx;
			double dy = p[1] - fy;
			double dz = p[2] - fz;

			double c[2][2][2]; //contains how strong the vector at each corner pulls using a dot product

			//gives each of those points a random value
			//adding 0 to fxyz is the floored values, adding 1 is the ceiled values, each discrete point is a combination of floors and ceils of each direction
			for (int cx = 0; cx < 2; cx++) {
				for (int cy = 0; cy < 2; cy++) {
					for (int cz = 0; cz < 2; cz++) {


						// & operator acts as a modulo for powers of 2 that truncates any number into less than 
						//xor operator acts as a reliable shuffler as small changes in value can affect xor significantly, ensuring close tiles don't get the same value

						//calculating the dot product gives how strong the pull of each directional vector is, the farther away the stronger
						c[cx][cy][cz] = dot(randvec[shuffle_x[(fx+cx) & 255] ^ shuffle_y[(fy+cy) & 255] ^ shuffle_z[(fz+cz) & 255 ]], vec3(dx-cx, dy-cy,dz-cz));
					}
				}
			}

			//hermite spline cubic interpolation so slopes are the same between changing values
			dx = dx * dx * (3 - (2 * dx));
			dy = dy * dy * (3 - (2 * dy));
			dz = dz * dz * (3 - (2 * dz));

			//trilinearly interpolate to find the weighted average of the point
			//interpolation reverses the strengths of the pulls, making it stronger the closer you are to a corner
			//it determines how much the strength should affect the value
			return (trilerp(c, dx, dy, dz));
		}

		double turbulence(const point3& p, int layers) const {
			double sum = 0;
			double amp = 1;

			//adds up layers of noise
			for (int i = 0; i < layers; i++) {
				//multiplying by the lower power of 2 with amp each time makes it so smaller layers have less impact on the noise
				//the bitwise represents frequency, the size of the detail itself
				sum += std::fabs(amp * noise(p * (1 << i)));
				amp *= 0.5;
			}

			//can be unnormalized because the chances of it exceeding 1 is really close to 0
			return sum;
		}
};