//@rename this file PhysicsSandbox
void Physics_Sandbox_Type::init() {
	analog_controls = array_from_uniform_struct<Analog_Control>(input.analog_controls);
	dig_controls = array_from_uniform_struct<Digital_Control>(input.dig_controls);

	//Copy boxes from the editor
	world.link_capacity = 128;
	world.mem_src = &game_state->heap_stack;
	world.init();
	fox_for (ibox, game_state->editor.boxes.len()) {
		world.push(collider_box_from_edited_box(game_state->editor.boxes[ibox]));
	}
		
	lights.link_capacity = 128;
	lights.mem_src = &game_state->heap_stack;
	lights.init();
	fox_for (ilight, game_state->editor.lights.len()) {
		lights.push(game_state->editor.lights[ilight]);
	}

	//Player
	player = {};
	player.init();
	player.pos = glm::vec3(0.0f, 10.0f, 0.0f);

	//---Tunable constant initialization
	//fric_scale_while_moving = 0.002f;
	fric_scale_while_stopping = 1.5f;
	standable_angle = glm::radians(50.0f);
	wps_air_walk_speed = 8.0f;
	inv_walk_accel_time = 0.25f; //@todo: make this in terms of seconds not ticks
	base_vel_dampen = 0.98f;
	high_vel_dampen = 0.95f;
	collision_margin = 5.0f;
	collision_resting_distance = 2.5f;
	collision_resolution_percent = 0.45f;
	dampen = 0.99f;
}
	
//@bug falling through the world on reset
bool Physics_Sandbox_Type::switch_to() {
	//---Setup GL state
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
	glCullFace(GL_FRONT);
	game_state->shade_solid->bind();
	bind_mesh_buffers();

	//---Setup controls
	game_state->cursor.is_locked = true;

	//---Setup player state
	player.init();
	player.phys_state = Entity_Player::falling;
	player.pos = glm::vec3(0.0f, 10.0f, 0.0f);
	zero(player.vel);
	zero(player.accel);

	//---Setup world
	world.remove_all();
	fox_for (ibox, game_state->editor.boxes.len()) {
		world.push(collider_box_from_edited_box(game_state->editor.boxes[ibox]));
	}
		
	//---Setup Lights
	lights.remove_all();
	fox_for(ilight, game_state->editor.lights.len()) {
		auto& newLight = lights.push_zero();
		newLight = game_state->editor.lights[ilight];
	}

	closest_distance_to_collider = 99999.0f;

	return true;
}

void Physics_Sandbox_Type::switch_from() {
	//Do nothing
}

void Physics_Sandbox_Type::update(float dt) {
	//---Physics
	// Calculate variable gravity and initial jump velocity
	player.jump_initial_vel = 2 * player.max_jump_height / player.time_to_jump_peak;

	game_state->cam.rotate(game_state->cursor.accum_rot);
		
	//Keep camera, player, and player collision body aligned
	game_state->cam.pos = player.pos;
	game_state->cam.pos.y += player.collision_body.half_height * 1.5f;

	player.collision_body.pos = player.pos;
	player.collision_body.pos.y += player.collision_body.half_height;

	//---Collision Detection
	bool no_collision = true;
	fox_for (ibox, world.len()) {
		//if (&world[ibox] != player.standing_on) {
			glm::vec3 sep_dir;
			float sep_amount;
			bool intersecting = gjk_collide(player.collision_body, world[ibox], sep_dir, sep_amount);
			if (intersecting) {
				//game_state->log.write_str("Warning: Unhandled deep collision!");
			} else {
				if (sep_amount < closest_distance_to_collider) {
					closest_distance_to_collider = sep_amount;
					iclosest_collider = ibox;
				}

				if (sep_amount < collision_margin) {
					//Consider the player colliding
					no_collision = false;

					//Correct translationally
					//player.pos += sep_dir * (collision_resting_distance - sep_amount); @todo figure out how we want to approach this @bug this line is causing it to get stuck on walls
					player.pos += sep_dir * ((collision_margin - sep_amount) * collision_resolution_percent);

					//Stop velocity in direction of collision
					auto vel_toward_collider = limit_to_axis(player.vel, -sep_dir);
					player.vel -= vel_toward_collider;
					if (sep_dir.y >= glm::cos(standable_angle)) {
						//Update player standing on
						player.norm_standing_on = sep_dir; //@todo is this what i should be using for this
						player.standing_on = &world[ibox];
						player.phys_state = Entity_Player::standing;
					}
				} //else no collision, do nothing
			} 
		//}
	}

	//@hack need to actually handle arbitrarily many collisions properly
	if (no_collision) {
		player.phys_state = Entity_Player::falling;
		player.standing_on = nullptr;
	}

	//Reset per frame variables
	glm::vec2 control_extents(input.analog_controls.move_right.extent(), input.analog_controls.move_forward.extent());
	auto control_len = glm::length(control_extents);
	auto player_moving = control_len > 0.005f;
		
	if (input.dig_controls.jump.was_pressed()
	    && player.phys_state == Entity_Player::standing) {
		player.to_peak_time_remaining = player.time_to_jump_peak;
		player.phys_state = Entity_Player::jump_squat;
	}

	//---Movement
	//Default gravity, we change this for jumping until we reach the peak
	gravity = glm::vec3(0.0f,
	                    -2.0f * player.max_jump_height / glm::pow(player.time_peak_to_floor, 2.0f),
	                    0.0f);
	zero(player.force_accum);
	zero(player.accel);
	player.force_accum += gravity;

	//@todo what if we are jumping and we hit the ground but still have upward velocity
	//      we may need to separate these states
	//      this would not be an issue if jump was purely instantaneous velocity
	//      so see above
	//      might however be necessary for fast fall?
	//Jump
	// pitch up is negative
	if (player.phys_state == Entity_Player::jump_squat) {
		//Start jumping camera animation
		static float timer = 6.f / 30.f;
		static float oscillator = timer * 15.f * pi / 4.f;
		static float old_pitch = 0.f;
		game_state->cam.rotation.pitch += pi * glm::sin(oscillator) / 96.f;
		timer -= dt;
		oscillator -= dt * 15.f * pi / 4.f;
		if (timer <= 0.f) {
			timer = 2.f / 30.f;
			oscillator = timer * 15.f * pi / 4.f;
			player.vel.y = player.jump_initial_vel;
			player.phys_state = Entity_Player::jumping;
		}
	} else if (player.phys_state == Entity_Player::jumping) {
		//Modified gravity for jumping
		gravity = glm::vec3(0.0f,
		                    -2.0f * player.max_jump_height / glm::pow(player.time_to_jump_peak, 2.0f),
		                    0.0f);
		player.to_peak_time_remaining -= dt;
		if (player.to_peak_time_remaining <= 0) {
			player.phys_state = Entity_Player::falling;
		}
	} else if (player.phys_state == Entity_Player::standing) {
		auto cur_speed = glm::length(player.vel);
		auto ratio_to_max_speed = fox_min(1.f, cur_speed / player.run_speed);
			
		// Apply run bob (y-axis offset)
		static float run_bob_input = 0.f;
		float base_bob_level;
		if (run_bob_input < player.run_jump_threshold) {
			base_bob_level = player.run_jump_bob_func.eval_at(run_bob_input);
		} else {
			base_bob_level = player.run_land_bob_func.eval_at(run_bob_input);
		}
		run_bob_input += player.run_bob_delta;
		if (run_bob_input >= player.full_run_cycle) {
			run_bob_input = 0.f;
		}
		game_state->cam.pos.y += ratio_to_max_speed * base_bob_level;

		// Head tilt (bank offset)
		static auto run_tilt_input = 0.0f;
		game_state->cam.rotation.bank = ratio_to_max_speed
			* glm::mix(player.max_head_tilt_bank * player.run_head_tilt_func.eval_at(run_tilt_input),
				game_state->cam.rotation.bank,
			           0.5f);
		game_state->cam.rotation.canonize();
		run_tilt_input += pi / 60.0f; //@todo pull out into constant
			
		// If we've input movement, update our direction and accelerate
		if (player_moving) {
			auto cur_dir = norm_or_zero(player.vel);
			auto wish_dir = make_orthogonal(game_state->cam.get_walk_dir(control_extents),
			                                player.norm_standing_on);
			  
			// Find out which direction we're going now
			auto wish_dir_ratio = player.turn_resistance_ratio.eval_at_clamp(ratio_to_max_speed, 0.f, 1.f);
				
			auto new_dir = glm::mix(cur_dir, wish_dir, wish_dir_ratio);
			new_dir = norm_or_zero(new_dir);
			player.vel = cur_speed * new_dir;

			// Update acceleration
			auto accel_ratio = player.accel_ratio.eval_at_clamp(ratio_to_max_speed, 0.0f, 1.0f);
			player.accel = new_dir * (player.base_walk_accel * accel_ratio);
		}
			
		//Apply normal force to partially/fully cancel gravity depending on angle of collider
		auto norm_force_len = -glm::dot(gravity, player.norm_standing_on);
		if (norm_force_len > 0.00005f) {
			auto norm_force = player.norm_standing_on * norm_force_len;
			player.force_accum += norm_force;

			//Apply friction in opposite direction of motion
			auto lin_vel = glm::length(player.vel);
			if (lin_vel > 0.0005f) {
				auto fric_force_len = norm_force_len
					* (player_moving ? fric_scale_while_moving : fric_scale_while_stopping);
				if (fric_force_len > lin_vel) {
					player.vel = glm::vec3();
				} else {
					player.vel += glm::normalize(player.vel) * -fric_force_len;
				}
			}
		}
	}

	//@todo dampen velocity
	player.accel += player.force_accum * player.inv_mass;
	player.pos += player.vel * dt + 0.5f * player.accel * (dt * dt);
	player.vel += player.accel * dt;
	//player.vel *= dampen;
	ticks++;
}

//---Render
void Physics_Sandbox_Type::render(float dt) {
	(void)dt;
	//---ImGui
	{
		static int last_console_toggle_tick = 0;
		static bool show_console = false;
		static bool game_gui_open = true;


		ImGui::SetNextWindowSize(ImVec2(0, 0), ImGuiCond_FirstUseEver);
		ImGui::Begin("dbgame", &game_gui_open, 0);
		ImGui::SliderFloat("Time to Peak", &player.time_to_jump_peak, 0.f, 2.f);
		ImGui::SliderFloat("Time to Floor", &player.time_peak_to_floor, 0.f, 2.f);
		ImGui::SliderFloat("Max Jump Height", &player.max_jump_height, 0, 200);
		ImGui::SliderFloat("Camera Pitch", &game_state->cam.rotation.pitch, -pi, pi);
		const char* player_phys_state_str = nullptr;
		switch (player.phys_state) {
		case Entity_Player::falling:
			player_phys_state_str = "falling";
			break;
		case Entity_Player::standing:
			player_phys_state_str = "standing";
			break;
		case Entity_Player::jumping:
			player_phys_state_str = "jumping";
			break;
		case Entity_Player::jump_squat:
			player_phys_state_str = "jump squat";
			break;
		default:
			fox_unreachable("invalid physics state for player");
		}
		ImGui::Text("State: "); ImGui::SameLine(); ImGui::Text(player_phys_state_str);
		ImGui::Text("Distance: %f", closest_distance_to_collider);
		ImGui::Text("icollider: %d", (uint32)iclosest_collider);
		ImGui::End();
	}

	fox_for (ibox, world.len()) {
		auto& box = world[ibox];
		if (box.using_material) {
			game_state->shade_textured->bind();
			draw_box_textured(box.get_srt(), box.material, lights);
		} else {
			game_state->shade_solid->bind();
			draw_box(box.get_srt(), box.color);
		}
	}
	game_state->shade_solid->bind();
	draw_point(player.pos, green_color);
}

bool Physics_Sandbox_Type::exec_console_command(const char* cmd) {
	//No console commands yet
	(void)cmd;
	return false;
}
