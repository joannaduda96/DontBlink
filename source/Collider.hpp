//Bounding geometry for collision detection
//@todo remove all of the draw functions from this file
//      we should just draw with draw.hpp if we need debug drawing of colliders
struct Collider {
	glm::vec3 pos;
	
	//Collision margin for GJK shallow intersections
	//This number means that if objects are within this distance
	//They are considered colliding
	//We do this because GJK gives us accurate separation vector and separation amount
	//if objects are separated, but if they aren't something more complex must be used
	//like EPA, basically this means all of our colliders are a sphere swept along whatever
	//they represent (box/cylinder/capsule/etc.)
	float margin;

	enum kind_type : uint8 {
		//@rename ck_
		uninitialized,
		box,
		capsule,
		cylinder,
	} kind;

	//Support function
	//returns furthest point in dir
	//in space of the collider
	glm::vec3 furthest(const glm::vec3& not_norm_dir) const;
};

//A plane, the surfPos is the offset from the plane origin if it were the xy plane
struct Collider_Plane : Collider {
	glm::vec3 normal;
	float dist_along_normal; //Distance of all plane points along normal (commonly d in plane equations)
	
	bool get_ray_intersection(float& out_intersect_dist, glm::vec3 wray_origin, glm::vec3 ray_dir) const {
		auto rayPlaneDot = glm::dot(ray_dir, normal);
		if (!is_almost(rayPlaneDot, 0.0f, 0.0000005f)) {
			out_intersect_dist = (dist_along_normal - glm::dot(wray_origin, normal)) / rayPlaneDot;
			return out_intersect_dist > 0.0f;
		}
		return false;
	}
};

struct Collider_Box;
struct ColliderAAB;
void box_from_aab(Collider_Box& outBox, const ColliderAAB& aab);

struct Collider_Box : Collider {
	//@rename extents
	glm::vec3 wextents;
	glm::vec3 axes[2]; //axes[3] stored implicitly as a cross product

	
	//@todo get rid of these, only editedboxes in the editor should have a color
	//      color should be associated via some other visible thing about the box
	//      like the mesh/texture of the cube
	glm::vec3 color;     
	bool using_material;  
	int material;                 

	void init() {
		kind = box;
	}
	
	glm::mat3 get_world_from_upright() const {
		glm::mat3 basis;
		fox_for (dim, 2) {
			basis[dim] = axes[dim];
		}
		basis[2] = glm::cross(basis[0], basis[1]); //NOTE: order is important x cross y = z
		return basis;
	}

	//@simplify only need entrance distance
	bool get_ray_intersection(float& outEntranceDist,
	                        float& outExitDist,
	                        const glm::vec3& wray_origin,
	                        const glm::vec3& ray_dir) {
		//Essentially 6 plane intersections
		float latestEntrance = std::numeric_limits<float>::min();
		float earliestExit = std::numeric_limits<float>::max();
		//Do our intersection in box space so the plane distances and normals line up with the origin
		auto rayOriginFromBox = wray_origin - pos;
		auto basis = get_world_from_upright();
		fox_for (dim, 3) {
			auto ray_dirOnAxis = glm::dot(ray_dir, basis[dim]);
			auto rayOriginOnAxis = glm::dot(rayOriginFromBox, basis[dim]);
			glm::vec2 intersects; //Get entrance and exit intersection distances
			fox_for (extreme, 2) {
				float extent = extreme ? wextents[dim] : -wextents[dim];
				intersects[extreme] = (extent - rayOriginOnAxis) / ray_dirOnAxis;
			}
			if (intersects[0] > intersects[1]) {
				//Swap intersects so minimum is 0
				auto t = intersects[0];
				intersects[0] = intersects[1];
				intersects[1] = t;
			}
			latestEntrance = fox_max(latestEntrance, intersects[0]);
			earliestExit = fox_min(earliestExit, intersects[1]);
			if (latestEntrance > earliestExit) {
				return false;
			}
		}
		outEntranceDist = latestEntrance;
		outExitDist = earliestExit;
		return true;
	}

	SRT get_srt() const {
		auto basis = get_world_from_upright();
		SRT transform = SRT::no_transform();
		transform.scale = wextents;
		transform.rot = glm::toQuat(basis);
		transform.translate = pos;
		return transform;
	}
	
    //Binding requirements: mesh, shadeSolid
	void draw(const glm::vec3& override_color) const;

	glm::vec3 normal_of_face_pointed_to(const glm::vec3& not_norm_dir) {
		auto world_from_upright = get_world_from_upright();
		fuint imost_pointed = 0;
		float most_parallelness = 0.0f;
		float signed_parallelness = 0.0f;
		fox_for (dim, 3) {
			signed_parallelness = glm::dot(world_from_upright[dim], not_norm_dir);
			auto parallelness = glm::abs(signed_parallelness);
			if (parallelness > most_parallelness) {
				most_parallelness = parallelness;
				imost_pointed = dim;
			}
		}

		return (signed_parallelness > 0.0f) ?
			(world_from_upright[imost_pointed]) : (-world_from_upright[imost_pointed]);
	}

	glm::vec3 furthest(const glm::vec3& not_norm_dir) const {
		auto world_from_upright = get_world_from_upright();
		auto box_not_norm_dir = glm::transpose(world_from_upright) * not_norm_dir;
		glm::vec3 furthest_corner;
		fox_for (dim, 3) {
			furthest_corner[dim] = (box_not_norm_dir[dim] >= 0.0f) ? wextents[dim] : -wextents[dim];
		}
		return world_from_upright * furthest_corner;
	}
};

//cylinder/Swept circle
struct Collider_Cylinder : Collider {
	glm::vec3 axis;
	float half_height;
	float radius;      //Radius of the swept circle

	void init() {
		kind = cylinder;
	}

	//Draw a sphere scaled along the x axis then rotate it so the x axis is aligned with sweep_axis
	//note: this is not actually a capsule but its close enough to give a good visualization for now
	void draw(const glm::vec3& color) const;

	glm::vec3 furthest(const glm::vec3& not_norm_dir) const {
		auto ray_dir = glm::normalize(not_norm_dir);
		//First cast a ray along an infinite cylinder
		auto dist_along_ray_to_circle = radius
			/ glm::length(ray_dir - limit_to_axis(ray_dir, axis));
		
		//Next calculate the distance to the plane most pointed to constituting either endcap
		//Use a relatively high epsilon because if it isn't pretty close to the direction of the normal
		//It will almost certainly be on the circle and not the plane
		float dist_along_ray_to_plane = 0.0f;
		auto ray_plane_dot = glm::dot(ray_dir, axis);
		if (ray_plane_dot > 0.001f) {
			dist_along_ray_to_plane = half_height / ray_plane_dot;
		} else if (ray_plane_dot < -0.001f) {
			dist_along_ray_to_plane = half_height / -ray_plane_dot;
		} else {
			return ray_dir * dist_along_ray_to_circle;
		}

		//Return whichever we hit first
		//We don't have to actually check if our plane hit is within the circular endcap
		//Because if it isn't we will have hit the circle first
		if (dist_along_ray_to_plane > dist_along_ray_to_circle) {
			return ray_dir * dist_along_ray_to_circle;
		}
		return ray_dir * dist_along_ray_to_plane;
	}

	SRT get_srt() const {
		SRT transform;
		transform.scale = glm::vec3(radius, half_height * 2.0f, radius);
		transform.rot = rotation_from_vectors(std_axis(1), axis);
		transform.translate = pos;
		return transform;
	}
};

glm::vec3 Collider::furthest(const glm::vec3& not_norm_dir) const {
	if (kind == box) {
		return ((Collider_Box const*)this)->furthest(not_norm_dir);
	} else {
		assert(kind == cylinder);
		return ((Collider_Cylinder const*)this)->furthest(not_norm_dir);
	}
}

//---GJK collision detection functions
//Is direction from point facing toward the origin from point
bool gjk_toward_origin(const glm::vec3& dir, const glm::vec3& point) {
	return glm::dot(dir, -point) > 0.0f;
}

//@simplify replace most of the triple_product's in GJK
//          with an align_orthagonal or some such function
//          with two parameters
//---Line GJK
bool gjk_update_simplex_line(max_array<glm::vec3>& simplex, glm::vec3& search_dir) {
	assert(simplex.len() == 2);
	//Line segment
	auto segment_vec = simplex[0] - simplex[1];
	if (gjk_toward_origin(segment_vec, simplex[1])) {
		//Within the segment, extend to triangle
		search_dir = triple_cross(segment_vec, -simplex[1], segment_vec);
	} else {
		//Need to keep searching past A toward origin
		//Reduce to point
		search_dir = -simplex[1];
		simplex.remove(0);
	}
	return false;
}

//---Triangle GJK
bool gjk_update_simplex_triangle(max_array<glm::vec3>& simplex, glm::vec3& search_dir) {
	assert(simplex.len() == 3);
	//Get normal
	auto side0 = simplex[0] - simplex[2];
	auto side1 = simplex[1] - simplex[2];
	auto tri_norm = glm::cross(side0, side1);
		
	//Check one traingle side
	auto side0_norm = glm::cross(side0, tri_norm);
	if (gjk_toward_origin(side0_norm, simplex[2])) {
		if (gjk_toward_origin(side0, simplex[2])) {
			//Reduce to line
			search_dir = triple_cross(side0, -simplex[2], side0);
			simplex.remove(1);
		} else {
			simplex.remove(0);
			return gjk_update_simplex_line(simplex, search_dir);
		}
	} else {
		auto side1_norm = glm::cross(tri_norm, side1);
		if (gjk_toward_origin(side1_norm, simplex[2])) {
			simplex.remove(0);
			return gjk_update_simplex_line(simplex, search_dir);
		} else {
			//Must be directly above or below
			//Keep triangle
			if (gjk_toward_origin(tri_norm, simplex[2])) {
				search_dir = tri_norm;
			} else {
				if (!gjk_toward_origin(-tri_norm, simplex[2])) {
					//Degenerate case
					int x = 0; //breakpoint
				}

				//Reverse triangle winding to make cross products in update_tetrahedron work out correctly
				auto v0 = simplex[1];
				auto v1 = simplex[0];
				simplex[0] = v0;
				simplex[1] = v1;
				search_dir = -tri_norm;
			}
		}
	}
	return false;
}

//---Tetrahedron GJK
bool gjk_update_simplex_tetrahedron(max_array<glm::vec3>& simplex, glm::vec3& search_dir) {
	auto edge0 = simplex[0] - simplex[3];
	auto edge1 = simplex[1] - simplex[3];
	auto edge2 = simplex[2] - simplex[3];
	//Calculate outward facing normals
	auto tri_norm01 = glm::cross(edge0, edge1);
	auto tri_norm02 = glm::cross(edge2, edge0);
	auto tri_norm12 = glm::cross(edge1, edge2);
	if (gjk_toward_origin(tri_norm01, simplex[3])) {
		if (gjk_toward_origin(tri_norm02, simplex[3])) {
			if (gjk_toward_origin(tri_norm12, simplex[3])) {
				//Degenerate case
				int x = 0; //breakpoint
			}

			//Reduce to edge 0
			simplex[1] = simplex[3];
			simplex.lenr() = 2;
			return gjk_update_simplex_line(simplex, search_dir);
		} else {
			if (gjk_toward_origin(tri_norm12, simplex[3])) {
				//Reduce to edge 1
				simplex[0] = simplex[1];
				simplex[1] = simplex[3];
				simplex.lenr() = 2;
				return gjk_update_simplex_line(simplex, search_dir);
			} else {
				//Reduce to tri 01
				simplex.remove(2);
				return gjk_update_simplex_triangle(simplex, search_dir);
			}
		}
	} else {
		if (gjk_toward_origin(tri_norm02, simplex[3])) {
			if (gjk_toward_origin(tri_norm12, simplex[3])) {
				//Reduce to edge 2
				simplex[0] = simplex[2];
				simplex[1] = simplex[3];
				simplex.lenr() = 2;
				return gjk_update_simplex_line(simplex, search_dir);
			} else {
				//Reduce to tri 02
				simplex.remove(1);
				return gjk_update_simplex_triangle(simplex, search_dir);
			}
		} else {
			if (gjk_toward_origin(tri_norm12, simplex[3])) {
				//Reduce to tri 12
				simplex.remove(0);
				return gjk_update_simplex_triangle(simplex, search_dir);
			} else {
				//No normal points towards origin, must be inside
				return true;
			}
		}
	}
}

//Get support on minkowski difference
glm::vec3 gjk_support(const Collider& c0,
                      const Collider& c1,
                      const glm::vec3& search_dir) {
	return (c0.furthest(search_dir)) - (c1.furthest(-search_dir) + c1.pos - c0.pos);
}

//---GJK main collision function
//Perform a GJK collision test between two colliders
//Returns whether they are colliding and if they aren't the least separating vector
//along with the distance between the two objects
//@bug termination condition not perfect, infinitely looping may just need tweaks to the
//@robustness epsilon values
bool gjk_collide(const Collider& c0,
                 const Collider& c1,
                 glm::vec3& out_sep_dir,
                 float& out_separation) {
	//Our termination condition, we must be getting closer to the origin
	//by at least this much
	constexpr auto closer_to_origin = 0.004f;
	glm::vec3 simplex_b[4];
	auto simplex = max_array_from_array(simplex_b);
	
	//Initialize simplex with arbitrary support
	auto support = gjk_support(c0, c1, c0.pos - c1.pos);
	simplex.push(support);
	auto search_dir = -support;
	auto closest_point = support;

	while (true) {
		support = gjk_support(c0, c1, search_dir);

		//Check if the point already lies in this shape
		if (simplex.len() == 1) {
			if (is_almost(simplex[0], support, 0.01f)) {
				break;
			}
		} else if (simplex.len() == 2) {
			auto ray_dir = simplex[0] - simplex[1];
			auto new_ray = support - simplex[1];
			if (is_almost(glm::dot(ray_dir, new_ray), 1.0f, 0.0001f)) {
				//Points are colinear so we can't get closer to the origin
				break;
			}
		} else {
			assert(simplex.len() == 3);
			//All we have to do here is check if the new point is coplanar with the traingle
			//because we know that if we continued with a triangle
			//we were searching above or below it, otherwise we would have reduced to line
			auto tri_norm = glm::normalize(search_dir);
			auto new_plane_dot = glm::dot(tri_norm, support);
			auto old_plane_dot = glm::dot(tri_norm, simplex[0]);
			if (is_almost(new_plane_dot, old_plane_dot, 0.7f)) {
				break;
			}
		}

		simplex.push(support);
		if (simplex.len() == 2) {
			gjk_update_simplex_line(simplex, search_dir);
		} else if (simplex.len() == 3) {
			if (gjk_update_simplex_triangle(simplex, search_dir)) {
				//Deep penetration, no separation info
				return true;
			}
		} else {
			assert(simplex.len() == 4);
			if (gjk_update_simplex_tetrahedron(simplex, search_dir)) {
				//Deep penetration, no separation info
				return true;
			}
		}
		
		//Get closest_point
		auto old_closest_point = closest_point;
		if (simplex.len() == 1) {
			closest_point = simplex[0];
		} else if (simplex.len() == 2) {
			closest_point = closest_point_on_line_seg_to_point(simplex[0],
			                                                   simplex[1],
			                                                   glm::vec3());
		} else {
			//Point directly above or below the triangle
			//The separation vector is the triangle normal scaled just such that it reaches
			//the triangle
			assert(simplex.len() == 3);
			auto tri_norm = glm::normalize(search_dir);
			//Choice of point here is arbitrary
			closest_point = limit_to_axis(simplex[0], tri_norm);
		}
#if 0
		if (len_sq(old_closest_point) - len_sq(closest_point) < (closer_to_origin * closer_to_origin)) {
			//If we aren't closer to the origin, we must not be colliding
			break;
		}
#endif
	}
	out_separation = glm::length(closest_point);
	out_sep_dir = closest_point / out_separation;
	return false;
}

//Collide two oriented boxes returning the axis of least penetration and amount
//Return true if boxA is colling with box_b
//Also return a vector which when added to B's pos will just separate the objects
//See Ericon's Collision Detection for a good reference to this code
bool is_box_colliding_with_box(Collider_Box box_a, Collider_Box box_b,
                               glm::vec3& out_wsep_Vec) {
	static const float error = 0.00000005f;
	float sep;
	float mostSep = -std::numeric_limits<float>::infinity();
	glm::mat3 rot_a_from_b, abs_rot_a_from_b;
	auto world_from_a = box_a.get_world_from_upright();
	auto world_from_b = box_b.get_world_from_upright();
	bool skipEdgeCases = false;
	fox_for (r, 3) {
		fox_for (c, 3) {
			//AFromB[r, c] = AFromWorld [row r] . world_from_b [col c]
			//AFromB[r, c] = world_from_a [col r] . world_from_b [col c]
			auto basisDot = glm::dot(world_from_a[r], world_from_b[c]);
			if (is_almost(glm::abs(basisDot), 1.0f, error)) {
				//Edges are nearly parallel, so don't test for edge edge intersections
				//because there will always be a face-face case if there is an intersection
				skipEdgeCases = true;
			}
			rot_a_from_b[r][c] = basisDot;
			abs_rot_a_from_b[r][c] = glm::abs(basisDot);
		}
	}

	//translation vector of B in A space
	auto trans_b_from_a = glm::transpose(world_from_a) * (box_b.pos - box_a.pos);
	//NOTE: don't care about negating because
	//we use absolute value
	auto transAFromB = glm::transpose(rot_a_from_b) * trans_b_from_a; 

	//Project radius of A/B onto the separating axis we are testing
	float ra = 0.0f;
	float rb = 0.0f;
	
	//---Test basis vectors of A as separating axes
	fox_for (dim, 3) {
		ra = box_a.wextents[dim];
		rb = glm::dot(box_b.wextents,
		              glm::row(abs_rot_a_from_b, dim)); //Basis vector of A in B space
		sep = glm::abs(trans_b_from_a[dim]) - (ra + rb);
		if (sep > 0) {
			return false;
		}
		if (sep > mostSep) {
			mostSep = sep;
			out_wsep_Vec = world_from_a[dim];
		}
	}

	//---Test basis vectors of B as separating axes
	fox_for (dim, 3) {
		ra = glm::dot(box_a.wextents,
		              abs_rot_a_from_b[dim]); //Basis vector of B in A space
		rb = box_b.wextents[dim];
		sep = glm::abs(transAFromB[dim]) - (ra + rb);
		if (sep > 0) {
			return false;
		}
		if (sep > mostSep) {
			mostSep = sep;
			out_wsep_Vec = world_from_b[dim];
		}
	}

	if (!skipEdgeCases) {
		//---Test cross product axes
		//NOTE: all of these are cross products of some standard axes with a basis vector of B in A space
		//      thusly the math is simple and only a limited number of elements from the translation and extents
		//      must be considered
	
		//A0 x B0
		ra = box_a.wextents[1] * abs_rot_a_from_b[2][0] + box_a.wextents[2] * abs_rot_a_from_b[1][0];
		rb = box_b.wextents[1] * abs_rot_a_from_b[0][2] + box_b.wextents[2] * abs_rot_a_from_b[0][1];
		sep = glm::abs(trans_b_from_a[2] * rot_a_from_b[1][0] - trans_b_from_a[1] * rot_a_from_b[2][0]) - (ra + rb);
		if (sep > 0) {
			return false;
		}
		if (sep > mostSep) {
			mostSep = sep;
			out_wsep_Vec = glm::normalize(glm::cross(world_from_a[0], world_from_b[0]));
		}
	
		//A0 x B1
		ra = box_a.wextents[1] * abs_rot_a_from_b[2][1] + box_a.wextents[2] * abs_rot_a_from_b[1][1];
		rb = box_b.wextents[0] * abs_rot_a_from_b[0][2] + box_b.wextents[2] * abs_rot_a_from_b[0][0];
		sep = glm::abs(trans_b_from_a[2] * rot_a_from_b[1][1] - trans_b_from_a[1] * rot_a_from_b[2][1]) - (ra + rb);
		if (sep > 0) {
			return false;
		}
		if (sep > mostSep) {
			mostSep = sep;
			out_wsep_Vec = glm::normalize(glm::cross(world_from_a[0], world_from_b[1]));
		}
	
		//A0 x B2
		ra = box_a.wextents[1] * abs_rot_a_from_b[2][2] + box_a.wextents[2] * abs_rot_a_from_b[1][2];
		rb = box_b.wextents[0] * abs_rot_a_from_b[0][1] + box_b.wextents[1] * abs_rot_a_from_b[0][0];
		sep = glm::abs(trans_b_from_a[2] * rot_a_from_b[1][2] - trans_b_from_a[1] * rot_a_from_b[2][2]) - (ra + rb);
		if (sep > 0) {
			return false;
		}
		if (sep > mostSep) {
			mostSep = sep;
			out_wsep_Vec = glm::normalize(glm::cross(world_from_a[0], world_from_b[2]));
		}
	
		//A1 x B0
		ra = box_a.wextents[0] * abs_rot_a_from_b[2][0] + box_a.wextents[2] * abs_rot_a_from_b[0][0];
		rb = box_b.wextents[1] * abs_rot_a_from_b[1][2] + box_b.wextents[2] * abs_rot_a_from_b[1][1];
		sep = glm::abs(trans_b_from_a[0] * rot_a_from_b[2][0] - trans_b_from_a[2] * rot_a_from_b[0][0]) - (ra + rb);
		if (sep > 0) {
			return false;
		}
		if (sep > mostSep) {
			mostSep = sep;
			out_wsep_Vec = glm::normalize(glm::cross(world_from_a[1], world_from_b[0]));
		}
	
		//A1 x B1
		ra = box_a.wextents[0] * abs_rot_a_from_b[2][1] + box_a.wextents[2] * abs_rot_a_from_b[0][1];
		rb = box_b.wextents[0] * abs_rot_a_from_b[1][2] + box_b.wextents[2] * abs_rot_a_from_b[1][0];
		sep = glm::abs(trans_b_from_a[0] * rot_a_from_b[2][1] - trans_b_from_a[2] * rot_a_from_b[0][1]) - (ra + rb);
		if (sep > 0) {
			return false;
		}
		if (sep > mostSep) {
			mostSep = sep;
			out_wsep_Vec = glm::normalize(glm::cross(world_from_a[1], world_from_b[1]));
		}
	
		//A1 x B2
		ra = box_a.wextents[0] * abs_rot_a_from_b[2][2] + box_a.wextents[2] * abs_rot_a_from_b[0][2];
		rb = box_b.wextents[0] * abs_rot_a_from_b[1][1] + box_b.wextents[1] * abs_rot_a_from_b[1][0];
		sep = glm::abs(trans_b_from_a[0] * rot_a_from_b[2][2] - trans_b_from_a[2] * rot_a_from_b[0][2]) - (ra + rb);
		if (sep > 0) {
			return false;
		}
		if (sep > mostSep) {
			mostSep = sep;
			out_wsep_Vec = glm::normalize(glm::cross(world_from_a[1], world_from_b[2]));
		}
	
		//A2 x B0
		ra = box_a.wextents[0] * abs_rot_a_from_b[1][0] + box_a.wextents[1] * abs_rot_a_from_b[0][0];
		rb = box_b.wextents[1] * abs_rot_a_from_b[2][2] + box_b.wextents[2] * abs_rot_a_from_b[2][1];
		sep = glm::abs(trans_b_from_a[1] * rot_a_from_b[0][0] - trans_b_from_a[0] * rot_a_from_b[1][0]) - (ra + rb);
		if (sep > 0) {
			return false;
		}
		if (sep > mostSep) {
			mostSep = sep;
			out_wsep_Vec = glm::normalize(glm::cross(world_from_a[2], world_from_b[0]));
		}

		//A2 x B1
		ra = box_a.wextents[0] * abs_rot_a_from_b[1][1] + box_a.wextents[1] * abs_rot_a_from_b[0][1];
		rb = box_b.wextents[0] * abs_rot_a_from_b[2][2] + box_b.wextents[2] * abs_rot_a_from_b[2][0];
		sep = glm::abs(trans_b_from_a[1] * rot_a_from_b[0][1] - trans_b_from_a[0] * rot_a_from_b[1][1]) - (ra + rb);
		if (sep > 0) {
			return false;
		}
		if (sep > mostSep) {
			mostSep = sep;
			out_wsep_Vec = glm::normalize(glm::cross(world_from_a[2], world_from_b[1]));
		}
	
		//A2 x B2
		ra = box_a.wextents[0] * abs_rot_a_from_b[1][2] + box_a.wextents[1] * abs_rot_a_from_b[0][2];
		rb = box_b.wextents[0] * abs_rot_a_from_b[2][1] + box_b.wextents[1] * abs_rot_a_from_b[2][0];
		sep = glm::abs(trans_b_from_a[1] * rot_a_from_b[0][2] - trans_b_from_a[0] * rot_a_from_b[1][2]) - (ra + rb);
		if (sep > 0) {
			return false;
		}
		if (sep > mostSep) {
			mostSep = sep;
			out_wsep_Vec = glm::normalize(glm::cross(world_from_a[2], world_from_b[2]));
		}
	}

	//We have found no separating axis so there is a collision
	//We also have the least penetrating axis, but we don't know if its pointing the right way
	//Since mostSep is a negative number we check if the vector is pointing away from A
	if (glm::dot(box_b.pos - box_a.pos, out_wsep_Vec) > 0.0f) {
		//Flip so we can move B to resolve
		out_wsep_Vec = -out_wsep_Vec;
	}
	out_wsep_Vec *= mostSep; //Scale our vector by the negative penetration (positive separation)

	return true;
}

#if 0
//---Unused colliders and code, may use them later
//If you add any of this back in please underscoreify it
void box_from_aab(ColliderBox& outBox, const ColliderAAB& aab) {	
	fox_for (dim, 2) {
		outBox.axes[dim] = std_axis(dim);
	}
	outBox.wextents = aab.wextents;
	outBox.pos = aab.pos;
}

//ColliderBox with standard basis vectors
struct ColliderAAB : Collider {
	glm::vec3 wextents;

	bool get_ray_intersection(float& outEntranceDist,
	                        float& outExitDist,
	                        glm::vec3 wray_origin,
	                        glm::vec3 ray_dir) const {
		ColliderBox asBox;
		box_from_aab(asBox, *this);
		return asBox.get_ray_intersection(outEntranceDist,
		                                outExitDist,
		                                wray_origin,
		                                ray_dir);
    }
    
    //Binding requirements: Mesh, shadeSolid
	void draw(const glm::vec3& color) const {
		ColliderBox asBox;
		box_from_aab(asBox, *this);
		asBox.draw(color);
    }
};

//Swept sphere/capsule
struct Collider_Capsule : Collider {
	glm::vec3 sweep_axis; //Axis sphere is swept along to produce capsule
	float sweep_dist;
	float radius;

	//Draw a sphere scaled along the x axis then rotate it so the x axis is aligned with sweep_axis
	//note: this is not actually a capsule but its close enough to give a good visualization for now
	void draw(const glm::vec3& color) {
		shadeSolid->setUniformV3(Shader::uhi_color, color);
		
		SRT cyl_transform;
		cyl_transform.scale = glm::vec3(radius, radius, sweep_dist * 2.0f);
		cyl_transform.rot = rotation_from_vectors(std_axis(2), sweep_axis);
		cyl_transform.translate = pos;
		SRT sphere_transform[2];
		fox_for (isphere, 2) {
			sphere_transform[isphere].scale = glm::vec3(radius);
			sphere_transform[isphere].rot = glm::quat();
			sphere_transform[isphere].translate = pos + sweep_axis * (isphere ? sweep_dist : -sweep_dist);
			shadeSolid->setUniformM4(Shader::uhi_transform, cam.screen_from_obj(sphere_transform[isphere]));
			sphere->draw(GL_TRIANGLES);
		}

		shadeSolid->setUniformM4(Shader::uhi_transform, cam.screen_from_obj(cyl_transform));
		::cylinder->draw(GL_TRIANGLES);
	}

	glm::vec3 furthest(const glm::vec3& not_norm_dir) const {
		
		//@todo do this!!
		return glm::vec3();
	}
};
#endif
