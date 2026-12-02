#pragma once
#include "hittable.h"
#include "material.h"
#include <fstream>
#include <filesystem>
#include <thread>
#include <mutex>

struct tile {
    int start_x;
    int end_x;
    int start_y;
    int end_y;
};



class camera {
	public:
        double aspect_ratio = 1.0;
        int img_width = 100;
        int sample_total = 10;

        //how much rays can recurse
        int max_depth = 10;

        double vfov = 90;

        point3 lookfrom = point3(0, 0, 0);
        point3 lookat = point3(0, 0, -1);
        vec3 vup = vec3(0, 1, 0);

        double defocus_angle = 0;
        double focus_dist = 10;

        color background = color(1.0, 0.65, 0.91);
        color background_2 = background;

        void ray_trace(const hittable_list& world) {
            initialize_variables();
            tile_divide();
            image_array = std::vector<color>(img_width * img_height);

            {
                //create several threads to render tiles
                std::vector<std::jthread> thread_pool;
                thread_pool.reserve(MAX_THREADS);
                for (unsigned int i = 0; i < MAX_THREADS; i++) {
                    //std::ref makes it so that jthread constructor doesn't copy world
                    thread_pool.emplace_back(&camera::thread_worker, this, std::ref(world));
                }
            }
            write_image();
        }

        void set_background(const color& bg1, const color& bg2) {
            background = bg1;
            background_2 = bg2;
        }
        void set_background(const color& bg) {
            background = bg;
            background_2 = bg;
        }

    private:
        int img_height = 200;
        point3 camera_location;
        vec3 first_pixel_corner;

        //distance between each pixel center
        vec3 pixel_distance_x;
        vec3 pixel_distance_y;

        //local axes for camera
        vec3 u, v, w;

        //disk where rays are randomly shot out from
        vec3 defocus_disk_x;
        vec3 defocus_disk_y;
        double sample_denominator = 1/sample_total;

        //contains tiles the image is broken into
        std::vector<tile> tile_array;
        int tile_size = 16;

        //linear collection of all unprocessed colors
        std::vector<color> image_array;

        //buffers for bilateral filtering (these are used for weights)
        std::vector<vec3> normal_buffers; //normal, obviously
        std::vector<color> albedo_buffers; //raw color
        std::vector<double> depth_buffers; //distance from camera
        std::vector<int> hit_buffers; //tracks which ones hit the background so they aren't weighted


        //multithreading variables
        const unsigned int MAX_THREADS = (std::thread::hardware_concurrency() > 0) ? std::thread::hardware_concurrency()-1 : 2;
        std::mutex tile_mutex;

        //sets up all variables
        void initialize_variables() {

            //divides 1 by samples so heavy division is avoided for calculating average color
            sample_denominator = 1.0 / sample_total;

            camera_location = lookfrom;

            img_height = int(img_width / aspect_ratio);
            img_height = (img_height < 1) ? 1 : img_height;

            int total_pixels = img_width * img_height;
            image_array = std::vector<color>(total_pixels);
            normal_buffers = std::vector<vec3>(total_pixels);
            albedo_buffers = std::vector<color>(total_pixels);
            depth_buffers = std::vector<double>(total_pixels);
            hit_buffers = std::vector<int>(total_pixels);


            //relative axes
            w = unit_vector(lookfrom - lookat);
            u = unit_vector(cross(vup, w));
            v = cross(w, u);

            double viewport_height = 2 * focus_dist * std::tan(degrees_to_radians(vfov)/2.0);
            double viewport_width = viewport_height * (double(img_width) / img_height);

            vec3 viewport_horiz = viewport_width * u;
            vec3 viewport_verti = viewport_height * -v ;

            pixel_distance_x = viewport_horiz / img_width;
            pixel_distance_y = viewport_verti / img_height;

            point3 viewport_corner = camera_location - (focus_dist*w) - viewport_horiz / 2 - viewport_verti / 2;
            first_pixel_corner = viewport_corner + (0.5 * (pixel_distance_x + pixel_distance_y));

            // find cone base radius for defocus
            double defocus_radius = focus_dist * std::tan(degrees_to_radians(defocus_angle) / 2);
            defocus_disk_x = defocus_radius * u;
            defocus_disk_y = defocus_radius * v;
        }

        //breaks up image into square tiles
        void tile_divide() {
            for (int i = 0; i < img_height; i += tile_size) {
                for (int j = 0; j < img_width; j += tile_size) {
                    tile current_tile;

                    current_tile.start_x = j;
                    current_tile.start_y = i;

                    //defaults to using image edge if square goes out of bounds
                    current_tile.end_x = std::min(j + tile_size, img_width);
                    current_tile.end_y = std::min(i + tile_size, img_height);

                    tile_array.push_back(current_tile);
                }
            }
        }

        //does ray calculations for a chunk and sends color to array
        void render_chunk(const hittable_list& world, const tile& chunk) {
            //i is row (y) j is column (x)
            for (int i = chunk.start_y; i < chunk.end_y; i++) {

//                std::clog << "image is " << int(i / (1.0 * img_height) * 100) << "% done.\n";

                for (int j = chunk.start_x; j < chunk.end_x; j++) {

                    int index_1d = (img_width * i) + j;
                    color pixel_color = color(0, 0, 0);

                    for (int sample = 0; sample < sample_total; sample++) {
                        ray current_ray = get_ray(i, j);
                        pixel_color += ray_color(current_ray, world,index_1d);
                    }
                    //average out all the colors and buffers from the samples
                    normal_buffers[index_1d] *= sample_denominator;
                    albedo_buffers[index_1d] *= sample_denominator;
                    depth_buffers[index_1d] *= sample_denominator;
                    image_array[(img_width * i) + j] = (pixel_color * sample_denominator);
                }
            }
        }

        void write_image() {

            const std::vector<vec3> filtered_array = bilateral_filter();
            //const std::vector<vec3>& filtered_array = image_array;

            //iterates through the array and sends rgb values into ppm file
            std::ofstream outFile("image.ppm");
            outFile << "P3\n" << img_width << ' ' << img_height << "\n255\n";

            for (int i = 0; i < filtered_array.size(); i++) {
                write_color(outFile, filtered_array[i]);
            }
            outFile.close();

            //calls python file to convert to png
            std::system("py src/pngConverter.py");
        }

        std::vector<color> bilateral_filter() {
            //higher sigmas means more blurred
            double pixel_sigma = -1/(2*1.75*1.75); //controls overall threshold
            double color_sigma = -1/(2*0.2*0.2); //controls color threshold
            double normal_sigma = -1/(2*0.2*0.2); //controls geometry threshold
            double albedo_sigma = -1 / (2*0.1*0.1); //controls pattern and texture threshold
            double depth_sigma = -1 / (0.1*0.1*2); //controls threshold between objects

            std::vector<color> filtered_array = std::vector<color>(img_width*img_height);

            for (int p = 0; p < image_array.size(); p++) {
                if (!hit_buffers[p]) {
                    filtered_array[p] = image_array[p];
                    continue;
                }
                int x = (p % img_width);
                int y = (p / img_width);
                //tonemap lowers intensity of bright "firefly" artifacts (white specks)
                color current = image_array[p];
                color current_tonemapped = tonemap(current);
                double weight_sum = 0;
                vec3 weight_color_sum = vec3(0, 0, 0);
                for (int r = -4; r < 5; r++) {
                    for (int c = -4; c < 5; c++) {
                        int i = x + c;
                        int j = y + r;
                        if (i < 0 || j < 0 || i >= img_width || j >= img_height) {
                            continue;
                        }
                        int q = p + (r * img_width) + c;
                        if (!hit_buffers[q]) {
                            continue;
                        }
                        color neighbor = image_array[q];
                        color neighbor_tonemapped = tonemap(neighbor);

                        double pixel_weight = std::exp(pixel_sigma * ((x - i) * (x - i) + (y - j) * (y - j)));
                        double color_weight = std::exp(color_sigma * ((current_tonemapped - neighbor_tonemapped)).length_squared());
                        double normal_weight = std::exp(normal_sigma * ((normal_buffers[p] - normal_buffers[q])).length_squared());
                        double albedo_weight = std::exp(albedo_sigma * ((albedo_buffers[p] - albedo_buffers[q])).length_squared());

                        double depth_numerator = (1 - (depth_buffers[q] / (depth_buffers[p] + 1e-4)));
                        double depth_weight = std::exp((depth_sigma) * depth_numerator * depth_numerator);

                        double final_weight = pixel_weight * color_weight * normal_weight * albedo_weight * depth_weight;
                        weight_sum += final_weight;
                        weight_color_sum += final_weight * neighbor;
                    }
                }
                filtered_array[p] = (weight_color_sum) / weight_sum;
            }
            return filtered_array;
        }


        //sends off a random ray in given pixel from a random location in defocus disk
        ray get_ray(int i, int j) {
            vec3 offset = random_sample();
            point3 pixel_sample = first_pixel_corner + ((j + offset.x()) * pixel_distance_x) + ((i + offset.y()) * pixel_distance_y);
            point3 ray_origin = (defocus_angle <= 0) ? camera_location : random_defocus_origin(); //defaults to camera center if angle is invalid
            vec3 ray_direction = pixel_sample - ray_origin;
            double time = random_double(); //assigns ray random point in time between 0,1
            return ray(ray_origin, unit_vector(ray_direction), time);
        }

        vec3 random_sample() const {
            return vec3(random_double() - 0.5, random_double() - 0.5, 0);
        }

        point3 random_defocus_origin() const {
            point3 p = random_in_unit_disk();
            return camera_location + (p[0] * defocus_disk_x) + (p[1] * defocus_disk_y);
        }

        
        color ray_color(const ray& start_ray, const hittable_list& world, int pix_index) {

            double y = ((double)pix_index/img_width) / (img_height - 1);
            color bg_gradient = background_2 * y + background * (1 - y);
            interval color_clamp_01 = interval(0, 1);
            bg_gradient = color(color_clamp_01.clamp(bg_gradient[0]), color_clamp_01.clamp(bg_gradient[1]), color_clamp_01.clamp(bg_gradient[2]));

            const interval rr_clamp = interval(0.05, 0.95);

            //these will be updated with each iteration
            ray r = start_ray; 

            color running_color = color(1,1,1); //since it is all 1, when multiplied with the first color it will be overwritten those values
            //serves as "potential" color in a way, since it is constantly multiplied with glow before adding to final, non emissives will
            //only change the potential without affecting final until a light source is hit where it will then be added properly

            color final_color = color(0, 0, 0);

            bool light_sampled = false; //if nee has been performed

            for (int i = 0; i < max_depth; i++) {
                hit_record rec;
                //check what the ray hits and return bg if nothing is hit
                if (!world.hit(r, interval(0.0001, infinity), rec)) {
                    
                    if (i == 0) {
                        albedo_buffers[pix_index] += bg_gradient;
                        normal_buffers[pix_index] += vec3(0, 0, 0);
                        depth_buffers[pix_index] += 0;
                    }
                    running_color *= bg_gradient;
                    final_color += running_color; //background counts as lighting so the object color can be added here
                    break;
                }

                //new ray starting from old hit point in direction of reflection
                ray scattered;
                color absorption;
                color glow = rec.mat->emit(rec.u, rec.v, rec.hit_point);

                //gets the base color and reflected ray of the object checks if the object is a non reflective light
                if (!rec.mat->scatter(r, rec, absorption, scattered)) {
                    if (i == 0) {
                        albedo_buffers[pix_index] += glow;
                        normal_buffers[pix_index] += rec.normal;
                        depth_buffers[pix_index] += rec.t;
                        hit_buffers[pix_index]++;
                    }
                    //if no direct light has been added, add the light normally
                    //this is so light isn't double counted if the ray bounced off a diffuse material that performed nee
                    if (!light_sampled) {
                        final_color += running_color*glow;
                    }
                    //stop the iteration as ray can't go anywhere anymore
                    break;
                }
                //first check if the object is a diffuse material which are non deterministic so nee can be performed
                if (!rec.mat->is_specular()) {
                    //pick a random point on a random light
                    vec3 random_dir = world.lights->random_direction(rec.hit_point, r.time());
                    double dist = random_dir.length();
                    random_dir = unit_vector(random_dir);
                    //get the probability of the ray hitting that light
                    double pdf = world.lights->pdf(rec.hit_point,random_dir, r.time());
                    if (pdf > 1e-30) {
                        //find how much the hit point faces that light
                        double facing = dot(random_dir, rec.normal);
                        if (facing >= 0) {
                            hit_record shadow_rec;
                            //fire a ray to see if no objects blocks the light
                            if (world.shadow_hit(ray(rec.hit_point, random_dir, r.time()), interval(0.0001, dist + 0.0001), shadow_rec)) {
                                color direct_light = rec.mat->direct_light_denominator(rec, random_dir) * shadow_rec.mat->emit(shadow_rec.u, shadow_rec.v, shadow_rec.hit_point) / pdf;

                                //clamp to prevent rare light hits from creating fireflies
                                direct_light = color(std::fmin(direct_light[0], 50), std::fmin(direct_light[1], 50), std::fmin(direct_light[2], 50));

                                final_color += running_color * direct_light;
                            }
                        }
                    }
                    light_sampled = true;
                }
                else {
                    if (!light_sampled) {
                        final_color += running_color * glow;
                    }
                }

                //update buffers for first hit alone
                if (i==0) {
                    albedo_buffers[pix_index] += absorption;
                    normal_buffers[pix_index] += rec.normal;
                    depth_buffers[pix_index] += rec.t;
                    hit_buffers[pix_index]++;
                }

                running_color *= absorption;

                //make next iteration pick up from the reflected ray
                r = scattered;

                //russian roulette algorithm
                //rays have a chance to instantly terminate, increasing chance with how darker they get
                if (i >= 4) {
                    //picks the brightest color to use as termination chance
                    //uses brightest so that vibrant neons don't get terminated for lacking other color channels
                    double blank_shots = std::max({ running_color[0], running_color[1], running_color[2] });
                    blank_shots = rr_clamp.clamp(blank_shots); //make sure every ray can be killed no matter brightness and prevent 0 division

                    //fire the gun, if the random shot is greater than the blank_shots, kill the ray
                    //the darker the ray the higher the chance random_double is greater
                    if (random_double() > blank_shots) {
                        break;
                    }
                    running_color /= blank_shots; //if the ray survives, boost its brightness to make up for the other samples that may die
                }
            }

            return final_color;
        }
        
        void thread_worker(const hittable_list& world) {
            while (true) {
                
                tile rendering_tile;
                //new scope created so lock auto destroys
                {
                    //prevents other threads from accessing tile list temporarily
                    std::lock_guard<std::mutex>lock(tile_mutex);
                    if (tile_array.size() == 0) {
                        return;
                    }
                    rendering_tile = tile_array.back();
                    tile_array.pop_back();
                }
                render_chunk(world, rendering_tile);
            }
        }
};