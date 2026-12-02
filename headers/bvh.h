#pragma once
#include "aabb.h"
#include "hittable.h"
#include "hittable_list.h"
#include <algorithm>

//bvh is a binary tree, space is continually divided into 2 halves until the primitives are reached
/*
	     o (root)
   	     /\
(left)  o  o (right)

*/


class bvh_node : public hittable {
	private:
		//left and right are bvh nodes the current one is divided into
		shared_ptr<hittable> left;
		shared_ptr<hittable> right;
		aabb bbox; //this node's box

		//compares if the bounding box is located after or before in the given axis
		static bool compare_box(const shared_ptr<hittable> a, const shared_ptr<hittable> b, int axis) {
			interval box_a_interv = a->bounding_box().axis_interval(axis);
			interval box_b_interv = b->bounding_box().axis_interval(axis);
			return box_a_interv.min < box_b_interv.min;
		}

	public:
		bvh_node(hittable_list scene) : bvh_node(scene.objects, 0, scene.objects.size()) {
			/*
			this constructor just takes the information from a simpler argument to pass into a 
			more detailed constructor which will form the whole tree
			*/
		}

		//this constructor makes the tree
		// start and end define the interval in the list that is currently being looked at
		bvh_node(std::vector<shared_ptr<hittable>>& objects, size_t start, size_t end) {
			
			//empty bbox to build from
			bbox = aabb::empty;
			for (int i = start; i < end; i++) {
				//iterates through every object and adds its bounds to the bounding box
				bbox = aabb(bbox, objects[i]->bounding_box());
			}

			int axis = bbox.longest_axis();

			size_t object_length = end - start;

			//if only one object remains make the bounding box of that object the node's bounding box
			if (object_length == 1) {
				left = right = objects[start];
			}
			else if (object_length == 2) { //if only 2 objects remain, assign the last 2 nodes to them
				left = objects[start];
				right = objects[start + 1];
			}
			else {
				//sorts only the objects in the range
				std::sort(std::begin(objects) + start, std::begin(objects) + end, [axis](const shared_ptr<hittable> a, const shared_ptr<hittable> b) {
					return compare_box(a, b, axis);
					});
				//recursively splits the objects in half into bounding boxes until 1 or 2 objects is reached
				size_t middle = (object_length / 2) + start;
				left = make_shared<bvh_node>(objects, start, middle);
				right = make_shared<bvh_node>(objects, middle, end);
			}
			// set the  bounding box to spans all child nodes
			bbox = aabb(left->bounding_box(), right->bounding_box());

		}

		bool hit(const ray& r, interval range, hit_record& record) const override {
			//first make sure the ray does hit this box
			if (!bbox.hit(r, range)) {
				return false;
			}

			//recursively scan if it intersects with anything in child nodes
			bool hit_left = left->hit(r, range, record); // -> dereferences because left is a smart pointer

			//continues with same interval if nothing in other node or from before the hit point if the other node does hit to see if something hits before that
			bool hit_right = right->hit(r, interval(range.min, hit_left ? record.t : range.max), record);

			return hit_left || hit_right;
		}
		aabb bounding_box() const override{
			return bbox;
		}

		bool shadow_hit(const ray& r, interval range, hit_record& record) const override {
			if (!bbox.hit(r, range)) {
				return false;
			}
			//difference between this and the other is that it doesn't look for a closer hittable and immediately returns true if anything is hit
			return left->hit(r, range, record) || right->hit(r, range, record);
		}
};