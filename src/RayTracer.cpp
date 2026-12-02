
#include <fstream>
#include <iostream>
#include "scenes.h"

int main()
{
    int input;
    std::cout << "Which scene would you like to render?";
    std::cin >> input;
    switch (input) {
        case 1: std::cout << "Rendering Sphere Field..."; sphere_field(); break;
        case 2: std::cout << "Rendering Checkered Spheres..."; checkered_spheres(); break;
        case 3: std::cout << "Rendering Texture Sphere..."; texture_sphere(); break;
        case 4: std::cout << "Rendering Noise Sphere..."; noise_sphere(); break;
        case 5: std::cout << "Rendering Quads..."; quads(); break;
        case 6: std::cout << "Rendering Sphere Light..."; sphere_lighting(); break;
        case 7: std::cout << "Rendering Cornell Box..."; cornell_box(); break;
        case 8: std::cout << "Rendering Metalheart..."; metalheart(); break;
        default: std::cout << "Rendering Sphere Field..."; sphere_field(); break;
    }
    
    return 0;
}