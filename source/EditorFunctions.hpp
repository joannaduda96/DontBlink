void Grid::draw(glm::vec3 color) const {
	fuint other_axes[2];
	iother_two_std_axes(other_axes, norm_axis);
	auto half_lines = (float)(count_lines / 2);
	glm::vec3 line_points[2];
		
	fox_for (dim, 2) {
		line_points[0] = line_points[1] = wcenter;
			
		line_points[0][other_axes[dim]] -= wline_dist * half_lines;
		line_points[0][other_axes[1 - dim]] -= wline_dist * half_lines;
			
		line_points[1][other_axes[dim]] -= wline_dist * half_lines;
		line_points[1][other_axes[1 - dim]] += wline_dist * half_lines;

		fox_for (_, count_lines) {
			draw_line(line_points[0], line_points[1], color);
			line_points[0][other_axes[dim]] += wline_dist;
			line_points[1][other_axes[dim]] += wline_dist;
		}
	}

	draw_point(wcontrol_point, color);
}

void Rotational_Grid::draw() const {
	SRT circle_transform = SRT::no_transform();
	circle_transform.scale = glm::vec3(wscale);
	circle_transform.rot = glm::toQuat(rot_world_from_std_axis_as_z(rot_axis));
	circle_transform.translate = wcenter;

	game_state->shade_circle->bind();
	draw_circle(circle_transform, green_color, resolution);
		
	game_state->shade_solid->bind();
	draw_line(wcenter, wcontrol_point, red_color);
}

void Edited_Box::draw(glm::vec3 drawColor) const {
	SRT transform = get_srt();
	if (!using_material) {
		draw_box(transform, drawColor);
	}
}

void Box_Brush::control(Grid& grid, Editor_Input_Type& input) {
	preview = false;
		
	//First check if point is valid
	if (grid.is_control_ray_intersecting) {
		control_points[status] = grid.wcontrol_point;
		if (status == no_points) {
			//No check
		} else if (status == point) {
			fuint other_axes[2];
			iother_two_std_axes(other_axes, old_norm_axis);
			fox_for (dim, 2) {
				if (is_almost(control_points[0][other_axes[dim]],
				              control_points[1][other_axes[dim]],
				              0.005f)) {
					return;
				}
			}
		} else if (status == square) {
			if (is_almost(control_points[2][old_norm_axis], control_points[1][old_norm_axis], 0.005f)) {
				return;
			}
		}

		if (input.dig_controls.select.was_pressed()) {
			status = (StatusType)(status + 1);
			if (status == square) {
				//Change axis of grid intelligently by using the one that the camera is most looking at
				auto look_axis = game_state->cam.axis(2);
				fuint ia[2]; //index axis
				fox_for (iia, 2) { //index index axis
					ia[iia] = (old_norm_axis + iia + 1) % 3;
				}
				if (glm::abs(look_axis[ia[0]]) > glm::abs(look_axis[ia[1]])) {
					grid.norm_axis = ia[0];
				} else {
					grid.norm_axis = ia[1];
				}
			}
		} else {
			preview = true;
		}
	}
}

//Binding requirements: mesh
void Box_Brush::draw() const {
	game_state->shade_solid->bind();
	auto drawStatus = status;
	const auto& preview_color = red_color;
	const auto& final_color = green_color;
	if (preview) {
		drawStatus = (StatusType)(drawStatus + 1);
	}
	if (drawStatus == square) {
		auto world_from_grid = rot_world_from_std_axis_as_z(old_norm_axis);
		glm::vec2 wscale;
		fox_for (dim, 2) {
			glm::vec2 axialLens;
			fox_for (ipoint, 2) {
				axialLens[ipoint] = glm::dot(world_from_grid[dim], control_points[ipoint]);
			}
			wscale[dim] = glm::abs(axialLens[0] - axialLens[1]) * 0.5f;
		}
		auto rot = glm::toQuat(world_from_grid);
		auto wmidpoint = midpoint(control_points[0], control_points[1]);
		draw_square(wmidpoint, rot, wscale, preview ? preview_color : final_color);
	} else if (drawStatus == cuboid) {
		Edited_Box eb;
		getBox(eb);
		eb.draw(preview ? preview_color : final_color);
	}
}
	
void Editor_Sandbox_Type::init() {
	world_from_axes = ST::no_transform();
	world_from_axes.scale = glm::vec3(100.f);
	wps_fly_speed = 80.0f;
		
	grid.wcontrol_point = glm::vec3(0.0f);
	grid.norm_axis = 1;
	grid.wline_dist = 2.f;
	grid.count_lines = 81;
	local_movement_grid.wline_dist = 2.0f;
	local_movement_grid.count_lines = 20;
	local_movement_grid.locked = true;
		
	rgrid.resolution = 48;
	rgrid.init();

	// Initialize dynamic list of entities for the layer
	entities.link_capacity = 50;
	entities.mem_src = &game_state->heap_stack;
	entities.init();

	boxes.link_capacity = 50;
	boxes.mem_src = &game_state->heap_stack;
	boxes.init();

	lights.link_capacity = 50;
	lights.mem_src = &game_state->heap_stack;
	lights.init();

	lights.push(create_light(glm::vec3(4, 10, 4), red_color, 0));
	lights.push(create_light(glm::vec3(0, 10, 0), green_color, 0));
	lights.push(create_light(glm::vec3(-4, 10, -4), blue_color, 0));

	selected_light = -1;

	iselected_box = -1;

	// Load in meshes for objects in the object chooser
	drawables = game_state->heap_stack.alloc_array<Component_Visible>(2);
        
	SRT base_transform = SRT::no_transform();
	base_transform.scale = glm::vec3(.5f);
        
	Component_Visible visible_cube;
	visible_cube.m = game_state->cube_mesh;
	visible_cube.transform = base_transform;
	drawables[0] = visible_cube;
	Component_Visible player;
	player.m = &game_state->asset_table.get_mesh("models/player.fbx");
	player.transform = base_transform;
	drawables[1] = player;
        
	active_drawable = (Drawable_Kind)0;
 
	// Set up undo list
	actions.buf = game_state->heap_stack.alloc_array<Editor_Action>(1000);
	undos.buf = game_state->heap_stack.alloc_array<Editor_Action>(1000);

	cam_mode = locked;
}

bool Editor_Sandbox_Type::switch_to() {
	glActiveTexture(GL_TEXTURE0);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
	glCullFace(GL_BACK);

	//@todo move this elsewhere
	//@todo should every layer have its own camera?
	//      probably
	game_state->cam.pos = glm::vec3(0.0f, 20.0f, -10.f);
	game_state->cam.rotation.data = glm::vec3(glm::radians(20.0f), 0.0f, 0.f);
	return true;
}

void Editor_Sandbox_Type::switch_from() {
	//Do nothing
}

bool Editor_Sandbox_Type::exec_console_command(const char* cmd) {
	if (Stricmp(cmd, "DRAW") == 0) {
		doing = drawing_box;
		box_brush.init(grid);
	} else if (Stricmp(cmd, "REMOVE") == 0) {
		//@todo: reimplement this but not bad
		//input.dig_controls.remove.is_down = true;
	} else if (Stricmp(cmd, "LOCK") == 0) {
		grid.locked = true;
	} else if (Stricmp(cmd, "EULER") == 0) {
		orientation_mode = Orientation_Mode::euler;
	} else if (Stricmp(cmd, "MATRIX") == 0) {
		orientation_mode = Orientation_Mode::mat;
	} else if (Stricmp(cmd, "QUAT") == 0) {
		orientation_mode = Orientation_Mode::quat;
	} else if (Stricmp(cmd, "CAM") == 0) {
		//@todo get rid of this
		cam_mode = old_cam_mode == locked ? free : locked;
	} else if (Stricmp(cmd, "SAVE") == 0) {
		save_editor();
	} else if (Stricmp(cmd, "RESTORE") == 0) {
		load_editor();
	} else if (Stricmp(cmd, "SAVETODISK") == 0) {
		save_game_data_to_disk();
	} else if (Stricmp(cmd, "LOAD") == 0) {
		load_game_data_from_disk();
		load_editor();
	} else {
		return false;
	}
		
	return true;
}

//Return either the ray from the cursor or forward camera if we are in camera mode
//@todo move to camera
glm::vec3 Editor_Sandbox_Type::get_control_ray_Dir() const {
	return game_state->cursor.is_locked ?
		game_state->cam.axis(2) : game_state->cam.get_cursor_dir(game_state->cursor.screen_pos);
}

//@todo see the todo.org file, there's a lot of polish that needs to go into the moving/drawing entities code here
void Editor_Sandbox_Type::update(float dt) {
	// Don't move the grid if GUI wants the mouse
	auto& gui_io = game_state->gui_context.IO;
	if (!gui_io.WantCaptureMouse) {
		grid.updateControlPoint(game_state->cam.pos, get_control_ray_Dir());
		local_movement_grid.updateControlPoint(game_state->cam.pos, get_control_ray_Dir());
	}		
		
	//---Camera fly
	//Camera translation
	game_state->cam.pos += game_state->cam.get_fly_vec(glm::vec3(input.analog_controls.move_right.extent(),
	                                                             input.analog_controls.move_py.extent(),
	                                                             input.analog_controls.move_forward.extent()),
	                                                   wps_fly_speed,
	                                                   dt);
		
	//---Edit level
	//Cycle through drawable entities
	if (input.dig_controls.next_drawable.was_pressed()) {
		active_drawable = (Drawable_Kind)((active_drawable + 1) % drawable_count);
	}

	//Add an entity
	if (input.dig_controls.create_entity.was_pressed()) {
		Component_Visible newEntity = drawables[active_drawable];
		newEntity.is_removed = false;
		newEntity.transform.translate = grid.wcontrol_point;
		entities.push(newEntity);
            
		Editor_Action newAction;
		newAction.edited = &entities[entities.len() - 1];
		newAction.kind = Editor_Action::add;
		actions.push(newAction);
	}
	if (input.dig_controls.cancel.was_pressed()) {
		if (doing == drawing_box) {
			box_brush.finish(grid);
		}
		doing = idle;
		iselected_box = -1;
	}

	// Handle the action stack
	if (input.dig_controls.undo.was_pressed()) {
		Editor_Action* oldAction = &actions[actions.len() - 1];
		actions.remove(actions.len() - 1);
		if (oldAction) {
			undos.push(*oldAction);
			oldAction->edited->is_removed = true;
		}
	}    
	if (input.dig_controls.redo.was_pressed()) {
		Editor_Action* undone = &undos[undos.len() - 1];
		undos.remove(undos.len() - 1);
		if (undone) {
			undone->edited->is_removed = false;
			actions.push(*undone);
		}
	}

	//Figure out what we're doing
	if (doing == idle) {
		if (input.dig_controls.select.was_pressed()) {
			fint old_iselected_box = iselected_box;
			iselected_box = -1;
			auto enterIntersect = std::numeric_limits<float>::infinity();
			fox_for (ibox, boxes.len()) {
				float newEnterIntersect;
				float newLeaveIntersect;
				if (boxes[ibox].get_ray_intersection(newEnterIntersect,
				                                     newLeaveIntersect,
				                                     game_state->cam.pos,
				                                     get_control_ray_Dir())) {
					if (newEnterIntersect < enterIntersect) {
						enterIntersect = newEnterIntersect;
						iselected_box = (fint)ibox;
					}
				}
			}

			// Make it so you have to double click to move box.
			if ((iselected_box == old_iselected_box) && iselected_box != -1) {
				local_movement_grid.wcenter = boxes[iselected_box].wcenter;
				local_movement_grid.norm_axis = grid.norm_axis; 
				local_movement_grid.wcontrol_point = boxes[iselected_box].wcenter; 
				doing = free_dragging_box;
			}
		}
		else if (input.dig_controls.draw_box.was_pressed()) {
			doing = drawing_box;
			box_brush.init(grid);
		} else if (input.dig_controls.rot_selected.was_pressed()) {
			if (iselected_box != -1) {
				doing = rot_selection;
				auto& sb = boxes[(fuint)iselected_box];
				rgrid.wscale = vec3_max_elem(sb.wextents) * (glm::sqrt(2.0f) + 0.1f);
				rgrid.wcenter = sb.wcenter;
			}
		} else if (input.dig_controls.remove.was_pressed()) {
			if (iselected_box != -1) {
				boxes.remove((fuint)iselected_box);
				iselected_box = -1;
			}
		} else {
			fox_for (iaxis, 3) {
				if (input.dig_controls.select_axis[iaxis].was_pressed()) {
					grid.norm_axis = iaxis;
				}
			}
		}
	}
	else if (doing == free_dragging_box) {
		boxes[iselected_box].wcenter = local_movement_grid.wcontrol_point;
			
		if (!input.dig_controls.select.is_down())
			doing = idle;
			
		// If we press an axis key, lock movement to that axis
		fox_for (iaxis, 3) {
			if (input.dig_controls.select_axis[iaxis].was_pressed()) {
				locked_axis = iaxis;
				doing = axis_locked_dragging_box;
			}
		}
	}
	else if (doing == axis_locked_dragging_box) {
		// Grab any user axis changes
		fox_for(iaxis, 3) {
			if (input.dig_controls.select_axis[iaxis].was_pressed()) {
				locked_axis = iaxis;
			}
		}

		// Update the object's distance along the locked axis
		if ((iselected_box != -1)) {
			//@TODO(thomas): This should use a plane collider
			int inormal_axis = (locked_axis + 1) % 3;
			glm::vec3 plane_normal = std_axis(inormal_axis);
			glm::vec3 cursor_dir = game_state->cam.get_cursor_dir(game_state->cursor.screen_pos);
			float t = -1.f * glm::dot(game_state->cam.pos, plane_normal) / glm::dot(cursor_dir, plane_normal);
			glm::vec3 plane_intersect_point = game_state->cam.pos + (t * cursor_dir);

			boxes[iselected_box].wcenter[locked_axis] = plane_intersect_point[locked_axis];
		}


		if (input.dig_controls.cancel.was_pressed()) {
			doing = free_dragging_box;
		}
		if (!input.dig_controls.select.is_down()) {
			doing = idle;
		}
	}
		
	else if (doing == drawing_box) {
		box_brush.control(grid, input);
		if (box_brush.status == Box_Brush::cuboid) {
			auto& newBox = boxes.push_zero();
			box_brush.getBox(newBox);
			box_brush.finish(grid);
			newBox.color = green_color;
			doing = idle;
		}
	}
	else if (doing == rot_selection) {
		if (iselected_box != -1) {
			auto& sb = boxes[iselected_box];
			// Finalize rotation 
			if (input.dig_controls.rot_selected.was_pressed()) {
				sb.end_rotate();
				temp_rot_single_angle = 0.f;
				doing = idle;
			} else {
				rgrid.updateControlPoint(game_state->cam.pos, get_control_ray_Dir());
					
				// If we switch to another axis, finalize the rotation on current one
				fox_for (iaxis, 3) {
					if (input.dig_controls.select_axis[iaxis].was_pressed()) {
						rgrid.rot_axis = iaxis;
						sb.end_rotate();
					}
				}
					
				// If we're using Euler angles, use the change in angle on current axis
				if (orientation_mode == euler) {
					glm::mat3 temp_rot_mat = glm::rotate(glm::radians(temp_rot_single_angle), sb.world_from_upright[rgrid.rot_axis]);
					sb.temp_world_from_upright = temp_rot_mat * sb.world_from_upright;
				}
					
				sb.is_under_rotation = true;
			}
		}
	}
}

void Editor_Sandbox_Type::render(float dt) {
	(void)dt;
	//---Gui
	ImGuiWindowFlags window_flags = 0;
	static bool entity_gui_open = true;
	static ImGuiTreeNodeFlags entity_header_flags = 0;
	static glm::vec3 selected_color = red_color;
	static str cur_entity_id_str = game_state->heap_stack.alloc_str(max_uint64_str_Len);
	static int ticks = 0; // for adding a little toggle lag
	static int last_console_toggle_tick = 0;

	if (game_state->gui_mode) {
		ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_Once);
		ImGui::SetNextWindowSize(ImVec2(300, 500));
		ImGui::Begin("dbeditor", &entity_gui_open, window_flags);
	}
	// If no entity is selected, don't show the entity menu
	if (iselected_box > -1) {
		entity_header_flags = ImGuiTreeNodeFlags_DefaultOpen;
	} else {
		entity_header_flags = 0;
	}
		
	// Entity menu
	if (game_state->gui_mode) {
		if (ImGui::CollapsingHeader("Entity Manager", entity_header_flags)) {
			ImGui::Text("Current Entity:");
			ImGui::SameLine(150); ImGui::Text(cur_entity_id_str.b);

			if (iselected_box > -1) {
				auto& selectedBox = boxes[iselected_box];
				ImGui::SliderFloat3("Position", glm::value_ptr(selectedBox.wcenter), -75, 75);
				ImGui::SliderFloat3("Scale", glm::value_ptr(selectedBox.wextents), 0, 250);
				if (orientation_mode == euler) {
					fuint cur_rot_axis = rgrid.rot_axis;
					if (cur_rot_axis == 0)
						ImGui::SliderFloat("pitch", &temp_rot_single_angle, -360.f, 360.f);
					else if (cur_rot_axis == 1)
						ImGui::SliderFloat("heading", &temp_rot_single_angle, -360.f, 360.f);
					else if (cur_rot_axis == 2)
						ImGui::SliderFloat("bank", &temp_rot_single_angle, -360.f, 360.f);
				}
				ImGui::Checkbox("Use Material", &selectedBox.using_material);
				if (selectedBox.using_material) {
					const char* material_names[] = { "Brick", "Oh Baby", "Wood" };
					ImGui::ListBox("Material", &selectedBox.current_material, material_names, 3);
				}
				else {

					ImGui::ColorEdit3("Color", glm::value_ptr(selectedBox.color));
				}


			}
		}
	if (ImGui::CollapsingHeader("Settings", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::SliderFloat("Flyspeed", &wps_fly_speed, 2.0f, 120.0f);
		ImGui::SliderFloat3("Axis length", &world_from_axes.scale[0], 0, 500);
		ImGui::SliderInt("Grid size", (int*)&grid.count_lines, 0, 500);
	}
	if (ImGui::CollapsingHeader("Lights", ImGuiTreeNodeFlags_DefaultOpen)) {
			
		if (selected_light == -1) selected_light = 0;
		const char* light_names[] = { "Light 1", "Light 2", "Light 3" };
		ImGui::ListBox("Lights", &selected_light, light_names, 3);
		ImGui::Checkbox(light_names[selected_light], &lights[selected_light].active);
		if (lights[selected_light].active) {
			if (lights[selected_light].intensity < .05f) lights[selected_light].intensity = .05f;

			ImGui::InputFloat("X", &lights[selected_light].pos.x, 2.0f, 4.0f, 3);
			ImGui::InputFloat("Y", &lights[selected_light].pos.y, 2.0f, 4.0f, 3);
			ImGui::InputFloat("Z", &lights[selected_light].pos.z, 2.0f, 4.0f, 3);
			ImGui::InputFloat("Intensity", &lights[selected_light].intensity, .5f, 1.0f, 3);
			ImGui::ColorEdit3("Color", glm::value_ptr(lights[selected_light].color));
		} else {
			lights[selected_light].intensity = 0.0f;
		}
	} else {
		selected_light = -1;
	}
	ImGui::End();
	}

	//---Axes, grids, control points
	bind_mesh_buffers();

	//@todo put axes on top of grid but not on top of control point
	draw_axes(100.0f);

	if (doing == rot_selection)
		rgrid.draw();

	game_state->shade_solid->bind();
	grid.draw(gray_color);
	if ((doing == free_dragging_box) || (doing == axis_locked_dragging_box))
		local_movement_grid.draw(red_color);
	box_brush.draw();
	fox_for (ibox, boxes.len()) {
		auto& box = boxes[ibox];
		if (box.using_material) {
			game_state->shade_textured->bind();
			draw_box_textured(box.get_srt(), box.current_material,lights);
		}
		else {
			game_state->shade_solid->bind();
			draw_mesh(box.get_srt(), box.color, game_state->cube_mesh);
		}
			
		if (ibox == (fuint)iselected_box) {
			SRT transform = box.get_srt();
			draw_wireframe_box(transform, red_color);
		}
			
	}
	
	//---Lights @todo same movement code for lights, probably should draw as spheres
	game_state->shade_solid->bind();
	fox_for (i, 3) {
		if (lights[i].active) {
			draw_point(lights[i].pos, lights[i].color);
		}
	}
	
	//---Entities
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	fox_for (indxEnt, entities.len()) {
		Component_Visible& cur = entities[indxEnt];
		if (!cur.is_removed) {
			game_state->shade_solid->set_uniform(Shader::uhi_M, cur.transform);
			game_state->shade_solid->set_view_transform_uniform();
			game_state->shade_solid->set_uniform(Shader::uhi_color, glm::vec3(.15f, .2f, .9f));
			cur.m->draw(GL_TRIANGLES);
		}
	}
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

	//@todo remove me
	Collider_Cylinder cyl;
	cyl.axis = std_axis(1);
	cyl.half_height = 10.0f;
	cyl.radius = 2.5f;
	cyl.pos = glm::vec3(0.0f, 0.0f, 0.0f);
	cyl.init();
	draw_mesh(cyl.get_srt(), pink_color, game_state->cylinder_mesh);
	
	//---Normals
	game_state->normal_visualizer->bind();
	draw_mesh_normals(cyl.get_srt(), blue_color, game_state->cylinder_mesh);
	fox_for (ibox, boxes.len()) {
		auto& box = boxes[ibox];
		draw_mesh_normals(box.get_srt(), blue_color, game_state->cube_mesh);
	}
}
