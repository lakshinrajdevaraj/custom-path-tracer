#pragma once
#include "rtgeneral.h"
#include "hittable_list.h"
#include "camera.h"
#include "material.h"
#include "bvh.h"
#include "quad.h"
#include "constant_medium.h"
#include "sphere.h"
#include "ellipsoid.h"

void checkered_spheres() {
    hittable_list world;
    shared_ptr<texture> checker_tex = make_shared<checker_texture>(0.2, color(0.9, 0.9, 0.9), color(0.9, 0.0, 0.2));
    shared_ptr<material> checker_mat = make_shared<lambertian>(checker_tex);

    world.add(make_shared<sphere>(point3(0, -10, 0), 10, checker_mat));
    world.add(make_shared<sphere>(point3(0, 10, 0), 10, checker_mat));


    camera cam;
    cam.aspect_ratio = 16 / 9.0;
    cam.img_width = 400;
    cam.vfov = 20;
    cam.lookfrom = point3(13, 2, 3);
    cam.lookat = point3(0, 0, 0);
    cam.vup = vec3(0, 1, 0);
    cam.defocus_angle = 0.2;
    cam.focus_dist = 10.0;
    cam.sample_total = 50;

    cam.ray_trace(world);
}

void sphere_field() {
    hittable_list world;

    shared_ptr<texture> checker = make_shared<checker_texture>(0.2, color(0.9, 0.9, 0.9), color(0.9, 0.0, 0.2));
    shared_ptr<material> ground_mat = make_shared<lambertian>(checker);
    world.add(make_shared<sphere>(point3(0, -1000, 0), 1000, ground_mat));

    for (int a = -11; a < 11; a++) {
        for (int b = -11; b < 11; b++) {
            double random_mat = random_double();
            shared_ptr<material> mat;
            point3 random_location = point3(a + 0.9 * random_double(), 0.2, b + 0.9 * random_double());
            if (random_mat < 0.25) {
                mat = make_shared<lambertian>(color::random());
                world.add(make_shared<sphere>(random_location, 0.2, mat));
            }
            else if (random_mat < 0.5) {
                mat = make_shared<metal>(color::random(), random_double());
                world.add(make_shared<sphere>(random_location, 0.2, mat));
            }
            else if (random_mat < 0.75) {
                mat = make_shared<iridescent_metal>(color::random(), random_double(), vec3::random(), vec3::random());
                world.add(make_shared<sphere>(random_location, 0.2, mat));
            }
            else {
                mat = make_shared<dielectric>(random_double() + 1);
                world.add(make_shared<sphere>(random_location, 0.2, mat));
            }
        }
    }
    world.add(make_shared<sphere>(point3(4, 1, 0), 1, make_shared<metal>(color(0.7, 0.7, 0.7), 0)));

    //takes all objects and makes it into a new hittable list made up of aabbs
    world = hittable_list(make_shared<bvh_node>(world));

    camera cam;
    cam.aspect_ratio = 16 / 9.0;
    cam.img_width = 400;
    cam.vfov = 20;
    cam.lookfrom = point3(13, 2, 3);
    cam.lookat = point3(0, 0, 0);
    cam.vup = vec3(0, 1, 0);
    cam.defocus_angle = 0.2;
    cam.focus_dist = 10.0;
    cam.sample_total = 100;

    cam.ray_trace(world);
}
void texture_sphere() {
    hittable_list world;
    shared_ptr<texture> texture = make_shared<image_texture>("test.png");
    shared_ptr<material> material = make_shared<lambertian>(texture);
    world.add(make_shared<sphere>(point3(0, 0, 0), 2, material));
    
    camera cam;
    cam.aspect_ratio = 16 / 9.0;
    cam.img_width = 400;
    cam.vfov = 20;
    cam.lookfrom = point3(13, 2, 12);
    cam.lookat = point3(0, 0, 0);
    cam.vup = vec3(0, 1, 0);
    cam.defocus_angle = 0;
    cam.focus_dist = 10.0;
    cam.sample_total = 100;
    cam.ray_trace(world);
}
void noise_sphere() {
    hittable_list world;

    shared_ptr<texture> noise = make_shared<noise_texture>(4);
    shared_ptr<material> ground_mat = make_shared<metal>(noise,0);
    world.add(make_shared<sphere>(point3(0, -1000, 0), 1000, ground_mat));
    world.add(make_shared<sphere>(point3(4, 1, 0), 1, ground_mat));

    world = hittable_list(make_shared<bvh_node>(world));

    camera cam;
    cam.aspect_ratio = 16 / 9.0;
    cam.img_width = 400;
    cam.vfov = 20;
    cam.lookfrom = point3(13, 2, 3);
    cam.lookat = point3(0, 0, 0);
    cam.vup = vec3(0, 1, 0);
    cam.defocus_angle = 0.2;
    cam.focus_dist = 10.0;
    cam.sample_total = 100;
    cam.background = color(0.2, 0.2, 1.0);

    cam.ray_trace(world);
}

void quads() {
    hittable_list world;

    shared_ptr<material> red = make_shared<lambertian>(color(0.8, 0, 0));
    shared_ptr<material> green = make_shared<lambertian>(color(0, 0.8, 0));
    shared_ptr<material> blue = make_shared<lambertian>(color(0, 0, 0.8));
    shared_ptr<material> magenta = make_shared<lambertian>(color(0.8, 0, 0.8));
    shared_ptr<material> yellow = make_shared<lambertian>(color(0.8, 0.8, 0));

    world.add(make_shared<quad>(point3(-3, -2, 5), vec3(0, 0, -4), vec3(0, 4, 0), red));
    world.add(make_shared<quad>(point3(-2, -2, 0), vec3(4, 0, 0), vec3(0, 4, 0), green));
    world.add(make_shared<quad>(point3(3, -2, 1), vec3(0, 0, 4), vec3(0, 4, 0), blue));
    world.add(make_shared<quad>(point3(-2, 3, 1), vec3(4, 0, 0), vec3(0, 0, 4), magenta));
    world.add(make_shared<quad>(point3(-2, -3, 5), vec3(4, 0, 0), vec3(0, 0, -4), yellow));

    camera cam;

    cam.aspect_ratio = 1.0;
    cam.img_width = 400;
    cam.sample_total = 100;
    cam.vfov = 80;
    cam.lookfrom = point3(0, 0, 9);
    cam.lookat = point3(0, 0, 0);
    cam.vup = vec3(0, 1, 0);

    cam.ray_trace(world);
}

void sphere_lighting() {
    hittable_list world;

    shared_ptr<texture> noise = make_shared<noise_texture>(4);
    shared_ptr<material> ground_mat = make_shared<lambertian>(noise);
    shared_ptr<material> ball_mat = make_shared<metal>(color(0.8,0.8,0.8), 0.0);
    world.add(make_shared<sphere>(point3(0, -1000, 0), 1000, ground_mat));
    
    world.add(make_shared<sphere>(point3(4, 1, 0), 1, ground_mat));

    shared_ptr<material> light = make_shared<diffuse_light>(color(10, 10, 10));
    world.add(make_shared<quad>(point3(3, 0.5, -2), vec3(1, 0, 0), vec3(0, 1, 0), light));
    world.add(make_shared<sphere>(point3(0, 4, 0), 0.5, light));


    world = hittable_list(make_shared<bvh_node>(world));

    camera cam;
    cam.aspect_ratio = 16 / 9.0;
    cam.img_width = 400;
    cam.vfov = 20;
    cam.lookfrom = point3(13, 2, 3);
    cam.lookat = point3(0, 0, 0);
    cam.vup = vec3(0, 1, 0);
    cam.defocus_angle = 0.2;
    cam.focus_dist = 10.0;
    cam.sample_total = 100;
    cam.background = color(0, 0, 0);

    cam.ray_trace(world);
}

void metalheart() {
    hittable_list world;

    shared_ptr<texture> ring_chrome = make_shared<chrome_texture>(10, color(0.05, 0.05, 0.1), color(0.75, 0.75, 0.8), color(0.1, 0.1, 0.2));
    shared_ptr<texture> core_chrome_emit = make_shared<chrome_texture>(4, color(0.7, 0.7, 2), color(0.8, 0.8, 3), color(0.4, 0.4, 1));
    shared_ptr<texture> core_chrome_albedo = make_shared<chrome_texture>(4, color(0.7, 0.7, 1), color(0.85, 0.85, 1), color(0.4, 0.4, 1));
    shared_ptr<material> ring_liquid = make_shared<metalheart_liquid>(ring_chrome, 3, vec3(2.5, 5, 3.2), 0.3, 4.3, 0.8, 0);
    shared_ptr<material> cyan_light = make_shared<diffuse_light>(color(18, 29, 30));
    shared_ptr<material> core_light = make_shared<metalheart_light>(core_chrome_albedo, core_chrome_emit);
    
    //ball = make_shared<rotate_xyz>(ball, vec3(0,0,0));
    //ball = make_shared<translate>(ball, vec3(0, 0, 0));
    shared_ptr<hittable> core = blob(vec3(1, 0.0, 16), 1.6, 20, 1.5, core_light);
    shared_ptr<hittable> ring = logarithmic_spiral(vec3(0, 0, 0), 0.072, 1.2 , 5, 0.01, 0.5, 0.085, ring_liquid);
    shared_ptr<hittable> ring2 = logarithmic_spiral(vec3(0, 0, 0), 0.075, 1.2, 9, 0.01, 0.5, 0.095, ring_liquid);
    shared_ptr<hittable> cyan_light_object = make_shared<quad>(vec3(-13, -55.0, 16), vec3(50, 0, 0), vec3(0, 0, 20), cyan_light);

    ring = make_shared<rotate_xyz>(ring, vec3(-30, 0, 25));
    ring2 = make_shared<rotate_xyz>(ring2, vec3(25, 180, -30));
    ring = make_shared<translate>(ring, vec3(1, 0, 16));
    ring2 = make_shared<translate>(ring2, vec3(1, 0, 16));

    world.add(ring);
    world.add(cyan_light_object);
    world.add(ring2);
    world.add(core);
    world.sort_lights();
    shared_ptr<hittable_list> lights = world.lights;
    world = hittable_list(make_shared<bvh_node>(world));
    world.lights = lights;

    camera cam;
    cam.aspect_ratio = 1.7777778;
    cam.img_width = 1920;
    cam.sample_total = 500;
    cam.max_depth = 50;
    cam.set_background(color(0.001, 0.005, 0.01), color(0.02,0.03,0.055));
    cam.vfov = 100;
    cam.lookfrom = vec3(-1, 0.25, 16.5);
    cam.lookat = vec3(0.9, -0.1, 16);
    cam.vup = vec3(0, 1, 0);

    cam.defocus_angle = 0;

    cam.ray_trace(world);
}
void cornell_box() {
    hittable_list world;

    shared_ptr<material> red = make_shared<lambertian>(color(0.63, 0.065, 0.05));
    shared_ptr<material> white = make_shared<lambertian>(color(0.725, 0.71, 0.68));
    shared_ptr<material> green = make_shared<lambertian>(color(0.14, 0.45, 0.091));
    shared_ptr<material> light = make_shared<diffuse_light>(color(15, 15, 15));

    world.add(make_shared<quad>(point3(0, 0, -555), vec3(0, 555, 0), vec3(0, 0, 555), red)); //left wall
    world.add(make_shared<quad>(point3(555, 0, 0), vec3(0, 0, -555), vec3(0, 555, 0), green)); // right wall
    world.add(make_shared<quad>(point3(0, 0, 0), vec3(555, 0, 0), vec3(0, 0, -555), white)); // ground
    world.add(make_shared<quad>(point3(555, 555, 0), vec3(-555, 0, 0), vec3(0, 0, -555), white)); //ceiling
    world.add(make_shared<quad>(point3(555, 0, -555), vec3(0, 555, 0), vec3(-555, 0, 0), white)); //back wall

    world.add(make_shared<quad>(point3(213, 554, -330), vec3(130, 0, 0), vec3(0, 0, 105), light));

    shared_ptr<hittable> small_box = make_shared<rotate_xyz>(box(point3(0, 0, 0), point3(165, 165, -165), white), vec3(0, -0.314, 0));
    shared_ptr<hittable> tall_box = make_shared<rotate_xyz>(box(point3(0, 0, 0), point3(165, 330, -165), white), vec3(0, 0.3925, 0));

    small_box = make_shared<translate>(small_box, vec3(265, 0.001, -65));
    tall_box = make_shared<translate>(tall_box, vec3(130, 0.001, -295));

    world.add(make_shared<constant_medium>(small_box, 0.01, color(1, 1, 1)));
    world.add(make_shared<constant_medium>(tall_box, 0.01, color(0, 0, 0)));

    world.sort_lights();
    shared_ptr<hittable_list> backup_lights = world.lights;

    world = hittable_list(make_shared<bvh_node>(world));
    world.lights = backup_lights;

    camera cam;
    cam.aspect_ratio = 1;
    cam.img_width = 600;
    cam.sample_total = 100;
    cam.max_depth = 8;
    cam.background = color(0, 0, 0);
    cam.vfov = 40;
    cam.lookfrom = vec3(278, 278, 800);
    cam.lookat = vec3(278, 278, 0);
    cam.vup = vec3(0, 1, 0);

    cam.defocus_angle = 0;

    cam.ray_trace(world);
}