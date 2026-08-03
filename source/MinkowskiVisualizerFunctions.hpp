//Mk Vis sandbox implementation
void Mk_Vis_Sandbox_Type::init() {
	analog_controls = array_from_uniform_struct<Analog_Control>(input.analog_controls);
	dig_controls = array_from_uniform_struct<Digital_Control>(input.dig_controls);
	cyl.axis = std_axis(1);
	cyl.half_height = 10.0f;
	cyl.radius = 2.5f;
	cyl.pos = glm::vec3(0.0f, 0.0f, 0.0f);
	cyl.init();			

	simplex.buf.b = simplex_b;
	simplex.buf.len = 4;

	glGenBuffers(1, &point_cloud_buffer);
}

bool Mk_Vis_Sandbox_Type::switch_to() {
#if 1
	fuint icollider = 0;
	if (game_state->editor.boxes.len() > icollider) {
		glEnable(GL_CULL_FACE);
		glCullFace(GL_FRONT);

		box = collider_box_from_edited_box(game_state->editor.boxes[icollider]);
		cyl = game_state->physics.player.collision_body;
		cyl.pos = glm::vec3(0.0f, 3.f, 0.0f);
		
		point_cloud = max_array_from_array(point_cloud_buf);
		fox_for (iang_xy, sphere_dirs_res) {
			auto ang_xy = (float)iang_xy * pi / (float)sphere_dirs_res;
			auto height = glm::cos(ang_xy);
			auto radius = glm::sin(ang_xy);
			fox_for (iang_xz, sphere_dirs_res) {
				auto ang_xz = (float)iang_xz * (2.0f * pi) / (float)sphere_dirs_res;
				glm::vec3 dir(glm::cos(ang_xz) * radius, height, glm::sin(ang_xz) * radius);
				Collider& c0 = cyl;
				Collider& c1 = box;
				auto new_point = gjk_support(c0, c1, dir);
				fuint _;
				if (!point_cloud.search_for(new_point, _)) {
					point_cloud.push(new_point);
				}
			}
		}
		//@todo for foxlib: maxArray.size
		glBindBuffer(GL_ARRAY_BUFFER, point_cloud_buffer);
		glBufferData(GL_ARRAY_BUFFER, point_cloud.len() * sizeof(glm::vec3), point_cloud.buf.b, GL_STATIC_DRAW);

		game_state->cam.pos = glm::vec3();
		terminated = not_terminated;
		return true;
	}
	return false;
#else
	return false; //Cannot visualize geometric difference with only one collider!
#endif
}

void Mk_Vis_Sandbox_Type::switch_from() {
	//Do nothing
}

void Mk_Vis_Sandbox_Type::update(float dt) {
	bind_mesh_buffers();
	game_state->shade_solid->bind();
	game_state->cam.rotate(game_state->cursor.accum_rot);
	game_state->cam.pos += game_state->cam.get_fly_vec(glm::vec3(input.analog_controls.da_left_right.extent(),
	                                                             input.analog_controls.eq.extent(),
	                                                             input.analog_controls.ws_left_forward.extent()),
	                                                   120.0f,
	                                                   dt);

	if (input.dig_controls.x.is_down()) {
		glEnable(GL_DEPTH_TEST);
	} else {
		glDisable(GL_DEPTH_TEST);
	}

	if (input.dig_controls.c.was_pressed()) {
		switch_to(); //Reset
	}

	//Draw boxes
	box.draw(pink_color);
	cyl.draw(blue_color);

	//Draw geometric difference point cloud
	game_state->shade_solid->set_uniform(Shader::uhi_M, glm::mat4()); //Identity
	game_state->shade_solid->set_view_transform_uniform();
	game_state->shade_solid->set_uniform(Shader::uhi_color, green_color);
	glBindBuffer(GL_ARRAY_BUFFER, point_cloud_buffer);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	glVertexAttribPointer(Shader::vah_pos, //attribute
	                      3,               //size
	                      GL_FLOAT,        //type
	                      GL_FALSE,        //normalized?
	                      0,               //stride
	                      0);    //array buffer offset);
	glDrawArrays(GL_POINTS, 0, point_cloud.len());
	//@todo put this into shader class
	//@todo consider a batch debug draw class
	bind_mesh_buffers();
	/*
	  fox_for (ipoint, point_cloud.len()) {
	  draw_point(point_cloud[ipoint], green_color);
	  }*/
	draw_point(glm::vec3(), red_color);

	Collider& c0 = cyl;
	Collider& c1 = box;
	if (!simplex.len()) {
		support = gjk_support(c0, c1, c0.pos - c1.pos);
		simplex.push(support);
		search_dir = -support;
		closest_point = support;
	}
		
	static float closer_to_origin = 0.004f;

	if (input.dig_controls.z.was_pressed()
	    && terminated == not_terminated) {
		if (update_simplex) {
			update_simplex = false;
			support = gjk_support(c0, c1, search_dir);
				
			//Check if the point already lies in this shape
			if (simplex.len() == 1) {
				if (is_almost(simplex[0], support, 0.01f)) {
					out_separation = glm::length(closest_point);
					out_sep_dir = closest_point / out_separation;
					terminated = duplicate_points;
				}
			} else if (simplex.len() == 2) {
				auto ray_dir = simplex[0] - simplex[1];
				auto new_ray = support - simplex[1];
				if (is_almost(glm::dot(ray_dir, new_ray), 1.0f, 0.0001f)) {
					//Points are colinear so we can't get closer to the origin
					out_separation = glm::length(closest_point);
					out_sep_dir = closest_point / out_separation;
					terminated = duplicate_points;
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
					out_separation = glm::length(closest_point);
					out_sep_dir = closest_point / out_separation;
					terminated = duplicate_points;
				}
			}

			simplex.push(support);
		} else {
			update_simplex = true;
			if (simplex.len() == 2) {
				gjk_update_simplex_line(simplex, search_dir);
			} else if (simplex.len() == 3) {
				gjk_update_simplex_triangle(simplex, search_dir);
			} else {
				assert(simplex.len() == 4);
				if (gjk_update_simplex_tetrahedron(simplex, search_dir)) {
					//Deep penetration, no separation info
					terminated = deep_collision;
				}
			}

			if (terminated == not_terminated) {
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
				if (len_sq(old_closest_point) - len_sq(closest_point) < (closer_to_origin * closer_to_origin)) {
					//If we aren't closer to the origin, we must not be colliding
					/*out_separation = glm::length(closest_point);
					out_sep_dir = closest_point / out_separation;
					terminated = no_collision;*/
				}
			}
		}
	}
		
	fox_for (isimplex_point, simplex.len()) {
		draw_point(simplex[isimplex_point], blue_color);
	}
	draw_point(closest_point, purple_color);
	if (terminated == no_collision || terminated == duplicate_points) {
		draw_vec(out_sep_dir * out_separation, glm::vec3(), orange_color);
	}
}

void Mk_Vis_Sandbox_Type::render(float dt) {
	(void)dt; //@todo split render function
}

bool Mk_Vis_Sandbox_Type::exec_console_command(const char* cmd) {
	//No console commands
	(void)cmd;
	return false;
}
