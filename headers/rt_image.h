#pragma once

#pragma warning (push, 0)

#define STB_IMAGE_IMPLEMENTATION
#define STBI_FAILURE_USERMSG
#include "../external/stb_image.h"

#include <cstdlib>
#include <iostream>

class rt_image {
	private:
		const int channel_count = 3; //3 bytes per pixel for red green and blue
		//arrays that will contain all rgb values, null until image is loaded
		float* fdata = nullptr;
		unsigned char* bdata = nullptr;
		int image_width = 0;
		int image_height = 0;
		int bytes_per_scanline = 0;

		static int clamp(int x, int min, int max) {
			if (x < min) { return min; }
			if (x > max-1) { return max-1; }
			return x;
		}
		static unsigned char float_to_byte(float value) {
			if (value <= 0) {
				return 0;
			}
			if (value >= 1) {
				return 255;
			}
			return 255 * value;
		}

		void convert_to_bytes() {
			//fill in bdata with fdata values as bytes 0-255
			int total_bytes = image_width * image_height * channel_count;
			//allocates heap memory to the array and makes bdata point to the first byte
			bdata = new unsigned char[total_bytes];

			unsigned char* bptr = bdata;
			float* fptr = fdata;

			for (int i = 0; i < total_bytes; i++, fptr++, bptr++) {
				//dereferences and directly grabs from heap memory
				*bptr = float_to_byte(*fptr);
			}
		}
	public:
		rt_image(){}

		//char* is a c-style string
		rt_image(const char* cfile_name) {
			std::string file_name = std::string(cfile_name);
			std::string texture_dir = "textures/";
			if (load(texture_dir + file_name)) {
				return;
			}
			std::cerr << "Could not load file " + file_name + "\n";
		}
		~rt_image() {
			delete[] bdata;
			//stbi float array is incompatible with native c++ memory management
			stbi_image_free(fdata);
		}
		bool load(const std::string& file_name) {
			int a = 0; //a is a placeholder that takes how ever many channels the original image had which will be ignored

			//loadf takes the image and returns a float array with every color channel
			fdata = stbi_loadf(file_name.c_str(), &image_width, &image_height, &a, channel_count);

			if (fdata == nullptr) {
				return false;
			}
			bytes_per_scanline = image_width * channel_count;
			convert_to_bytes();
			
			return true;
		}
		int width() const {
			return image_width;
		}
		int height() const {
			return image_height;
		}

		const unsigned char* pixel_data(int x, int y) const {
			//makes 3 bytes representing the rgb value for magenta next to each other in memory
			static unsigned char magenta[] = { 255, 0, 255 };
			if (fdata == nullptr) {
				return magenta;
			}
			x = clamp(x, 0, image_width);
			y = clamp(y, 0, image_height);

			return bdata + (x * channel_count) + (y * bytes_per_scanline);
			//this points to the red value of the pixel, adding 1 gives green, adding 2 gives blue
		}
};

#pragma warning (pop)