//A camera which generates model view projection matrices
static const float wnear_plane_dist = 0.6f;

struct Camera {
	//Perspective Projection matrix
	glm::mat4 screen_from_view;
	
	//Focal point position
	//@rename pos
	glm::vec3 pos;

	Angles_Rad rotation;
	float rad_max_cam_roll; // For head bob

	glm::vec2 wnear_plane_range;

	//Camera axis
	glm::vec3 axis(fuint iaxis) {
		return glm::row(view_from_world_rotation(), iaxis);
	}

	glm::vec3 get_cursor_dir(const glm::vec2& scr_cur_pos) {
		auto view_cur_pos = glm::vec3(scr_cur_pos * wnear_plane_range, wnear_plane_dist);
		auto view_cur_dir = glm::normalize(view_cur_pos);
		return world_from_view_rotation() * view_cur_dir;
	}

    // Returns the vector that moves extents * fly_speed
	glm::vec3 get_fly_vec(const glm::vec3& extents, float fly_speed, float dt) {
		glm::vec3 flyDir = (axis(0) * extents.x)
			             + (std_axis(1) * extents.y)
			             + (axis(2) * extents.z);
		auto flyLen = glm::length(flyDir);
		if (flyLen > 0.0000005f) {
			return flyDir / flyLen * fly_speed * dt * glm::length(extents);
		}
		return glm::vec3();
	}

	// Returns the vector on the XZ plane that the camera is facing
	glm::vec3 get_walk_dir(const glm::vec2 control_extents) {
		glm::vec2 axis_0_no_pitch(glm::cos(-rotation.y), glm::sin(-rotation.y));
		glm::vec2 axis_2_no_pitch(-glm::sin(-rotation.y), glm::cos(-rotation.y));
		auto walk2 = axis_0_no_pitch * control_extents[0] + axis_2_no_pitch * control_extents[1];
		return glm::normalize(glm::vec3(walk2[0], 0.0f, walk2[1]));
	}
	
	void rotate(glm::vec2 radRotOffset) {
		rotation.x += radRotOffset.x;
		rotation.y += radRotOffset.y;

		//Clamp X to stop camera looking so far down it becomes upside down
		if (rotation.x > pi * 0.5f) {
			rotation.x = pi * 0.5f;
		} else if (rotation.x < -pi * 0.5f) {
			rotation.x = -pi * 0.5f;
		}

		//Clamp Y to be between -pi and pi
		//don't actually change angular value just the representation
		if (rotation.y > pi) {
			rotation.y -= pi * 2.f;
		} else if (rotation.y < -pi) {
			rotation.y += pi * 2.f;
		}
	}

	// Currently just for camera head bob
	void bank(float rad_rot) {
	    rotation.bank += rad_rot;
		rotation.canonize();
	}

	glm::mat3 view_from_world_rotation() const {
		Angles_Rad negated = rotation;
		fox_for (idim, 3) {
			negated.data[idim] = -negated.data[idim];
		}
		return negated.to_mat3();
	}

	glm::mat3 world_from_view_rotation() const {
		return glm::transpose(view_from_world_rotation());
	}

	//Screen from world transformation matrix / view projection matrix / VP
	glm::mat4 screen_from_world() const {
		return screen_from_view * view_from_world();
	}

	glm::mat4 view_from_world() const {
		glm::mat4 view_from_world_trans;
		fox_for(dim, 3) {
			view_from_world_trans[3][dim] = -pos[dim];
		}
		return rot_mat4_from_mat3(view_from_world_rotation()) * view_from_world_trans;
	}

	//Set the screen_from_view perspective projection matrix
	//Using a given horizontal field of view and a y/x inverted aspect ratio of the screen
	void set_perspective_projection(float fov_x, float aspect_yx) {
		float halfRadFovX = fov_x * 0.5f;
		float tanFov = glm::tan(halfRadFovX);

		//near plane x/y range from -wnear_plane_range to +wnear_plane_range
		wnear_plane_range.x = tanFov * wnear_plane_dist;
		wnear_plane_range.y = wnear_plane_range.x * aspect_yx;

		//Where n = wnear_plane_range, x/yRange = wnear_plane_range.x/y
		//Before w division this results in vectors of
		//[n * x / xRange, n * y / yRange, -n, z]
		screen_from_view[0][0] = wnear_plane_dist / wnear_plane_range.x;
		screen_from_view[1][1] = wnear_plane_dist / wnear_plane_range.y;
		screen_from_view[2][2] = 0.0f; screen_from_view[3][2] = -wnear_plane_dist;
		screen_from_view[2][3] = 1.0f; screen_from_view[3][3] = 0.0f;
		//After w division this results in
		//[n * x / (xRange * z), n * y / (yRange * z), -n / z]
		
		//Z after clipping is -(wnear_plane_dist / z) which gives us values from -1 to 0
		//This gives better error than -1 to 1 and allows an infite far plane
		//see https://chaosinmotion.blog/2010/09/06/goodbye-far-clipping-plane/
	}
};
