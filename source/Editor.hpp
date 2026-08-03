//Level editor
struct Editor_Analog_Controls_Type {
	Analog_Control move_forward;
	Analog_Control move_right;
	Analog_Control move_py;
};
	 
struct Editor_Digital_Controls_Type {
	Digital_Control select;
	Digital_Control draw_box;
	Digital_Control use_free_cam;
	Digital_Control create_entity;
	Digital_Control next_drawable;
	Digital_Control undo;
	Digital_Control redo;
	Digital_Control cancel;
	Digital_Control rot_selected;
	Digital_Control select_axis[3];
	Digital_Control remove;
	Digital_Control show_console;
	Digital_Control move_forward;
	Digital_Control move_right;
};

struct Editor_Input_Type {
	Editor_Analog_Controls_Type analog_controls;
	Editor_Digital_Controls_Type dig_controls;
};

struct Grid {
	//Set before init
	fuint norm_axis;
	float wline_dist;
	fuint count_lines; //number of grid lines along each axis

	glm::vec3 wcontrol_point; //point where control ray intersects grid
	bool is_control_ray_intersecting;

	glm::vec3 wcenter;
	bool locked = false;
	
	//Set wcontrol_point to the intersection of the control ray (either camera or cursor)
	void updateControlPoint(glm::vec3 wcontrol_ray_origin, glm::vec3 control_ray_dir) {
		//Grid basis has x and y on plane and z = dist_along_normal
		Collider_Plane grid_plane;
		grid_plane.normal = std_axis(norm_axis);
		grid_plane.dist_along_normal = wcontrol_point[norm_axis];
		
		float intersect_dist;
		if (is_control_ray_intersecting = grid_plane.get_ray_intersection(intersect_dist,
		                                                                  wcontrol_ray_origin,
		                                                                  control_ray_dir)) {
			wcontrol_point = wcontrol_ray_origin + control_ray_dir * intersect_dist;
			
			//Grid snapping
			//Divide into an x and y basis for the grid then round to nearest wline_dist multiple
			fuint other_axes[2];
			iother_two_std_axes(other_axes, norm_axis);
			fox_for (dim, 2) {
				wcontrol_point[other_axes[dim]] = wline_dist * glm::round(wcontrol_point[other_axes[dim]]
				                                                          / wline_dist);
			}
			if (!locked) {
				wcenter = wcontrol_point;
			}
			wcontrol_point[norm_axis] = grid_plane.dist_along_normal; //Avoid rounding error which would offset grid

		}
	}
	
	//Binding requirements: shadeSolid, mesh
	//draws using wcontrol_point as an origin
	void draw(glm::vec3 color) const;
};

//@todo use a widget instead and improve it in general
struct Rotational_Grid {
	//Set
	fuint rot_axis;
	fuint resolution;
	glm::vec3 wcenter;
	float wscale;

	//Derived
	float rad_angular_resolution;
	float rad_control_angle;
	bool is_control_angle_active;
	glm::vec3 wcontrol_point; //For drawing vector to circle

	//Set before calling: resolution
	//Must be called whenever these parameters are changed
	void init() {
		rad_angular_resolution = 2.0f * pi / (float)resolution;
	}

	//Set before using: rot_axis, wcenter, wscale
	void updateControlPoint(glm::vec3 wcontrol_ray_origin, glm::vec3 control_ray_dir) {
		Collider_Plane grid_plane;
		grid_plane.normal = std_axis(rot_axis);
		grid_plane.dist_along_normal = wcenter[rot_axis];
		
		float intersect_dist;
		if (is_control_angle_active = grid_plane.get_ray_intersection(intersect_dist,
		                                                              wcontrol_ray_origin,
		                                                              control_ray_dir)) {
			wcontrol_point = wcontrol_ray_origin + control_ray_dir * intersect_dist;
			
			//Grid snapping
			//Divide into an x and y coordinates to get the angle of the rotation vector
			auto worldFromCircle = rot_world_from_std_axis_as_z(rot_axis);
			glm::vec2 circleControlPoint;
			fox_for (dim, 2) {
				circleControlPoint[dim] = glm::dot(worldFromCircle[dim],
				                                   glm::normalize(wcontrol_point - wcenter));
			}
			rad_control_angle = glm::atan(circleControlPoint.y, circleControlPoint.x);

			//Then snap the angle
			rad_control_angle = rad_angular_resolution * glm::round(rad_control_angle / rad_angular_resolution);
			circleControlPoint = glm::vec2(glm::cos(rad_control_angle), glm::sin(rad_control_angle)) * wscale;
			wcontrol_point = (worldFromCircle * glm::vec3(circleControlPoint, 0.0f)) + wcenter;
		}
	}

	//shadeSolid is bound after calling
	void draw() const;
};

struct Edited_Box;
Collider_Box collider_box_from_edited_box(const Edited_Box& eb);
//@todo make this contain a collider_box along with the extra information it needs
struct Edited_Box {
	glm::vec3 wextents;
	glm::vec3 wcenter;
	glm::vec3 color;
	glm::mat3 world_from_upright;
	glm::mat3 temp_world_from_upright;
	bool using_material=false;
	int current_material;
	// We're rotating this in the editor, so we want to know if we should draw it with
	// what we've rotated it by, or what we started with. 
	bool is_under_rotation;

	json to_json() {
		json box_json;
		box_json["wextents"] = glm_vec3_to_json(wextents);
		box_json["wcenter"] = glm_vec3_to_json(wcenter);
		box_json["color"] = glm_vec3_to_json(color);
		box_json["world_from_upright"] = glm_mat3_to_json(world_from_upright);
		return box_json;
	}

	void from_json(json& box_json) {
		wextents = glm_vec3_from_json(box_json["wextents"]);
		wcenter = glm_vec3_from_json(box_json["wcenter"]);
		color = glm_vec3_from_json(box_json["color"]);
		world_from_upright = glm_mat3_from_json(box_json["world_from_upright"]);
	}
	
	//Binding requirements: mesh, shadeSolid
	SRT get_srt() const {
		SRT transform = SRT::no_transform();
		transform.scale = wextents;
		transform.translate = wcenter;
		if (is_under_rotation) 
			transform.rot = glm::toQuat(temp_world_from_upright);
		else
			transform.rot = glm::toQuat(world_from_upright);
			
		return transform;
	}

	void end_rotate() {
		world_from_upright = temp_world_from_upright;
		is_under_rotation = false;
	}
	
	void draw(glm::vec3 drawColor) const;

	/*void drawTextured() {
	  SRT transform = this->getSRT();
	  draw_boxTextured(transform, current_material);
	  }*/

	
	bool get_ray_intersection(float& outEntranceDist,
	                          float& outExitDist,
	                          glm::vec3 wrayOrigin,
	                          glm::vec3 rayDir) const {
		auto cb = collider_box_from_edited_box(*this);
		return cb.get_ray_intersection(outEntranceDist,
		                               outExitDist,
		                               wrayOrigin,
		                               rayDir);
	}
};

Collider_Box collider_box_from_edited_box(const Edited_Box& eb) {
	Collider_Box cb;
	cb.pos = eb.wcenter;
	cb.wextents = eb.wextents;
	fox_for (dim, 2) {
		cb.axes[dim] = eb.world_from_upright[dim];
	}
	cb.color = eb.color;
	cb.using_material = eb.using_material;
	cb.material = eb.current_material;
	cb.init();
	return cb;
}

//A brush which constructs a box oriented with the grid
struct Box_Brush {
	glm::vec3 control_points[3];

	//Store these from grid
	fuint old_norm_axis;
	float old_dist_along_normal;

	enum StatusType {
		no_points,
		point,
		square,
		cuboid,
	} status;
	bool preview; //Preview next stage of selection

	Box_Brush() {}

	void init(Grid& grid) {
		old_norm_axis = grid.norm_axis;
		old_dist_along_normal = grid.wcontrol_point[old_norm_axis];
	}
	
	void finish(Grid& grid) {
		grid.norm_axis = old_norm_axis;
		grid.wcontrol_point[grid.norm_axis] = old_dist_along_normal;
		status = no_points;
	}
	
	//Control the editing of this plane collider along the given grid
	//Returns whether the plane collider is done being edited
	void control(Grid& grid, Editor_Input_Type& input);
	
	//Binding requirements: mesh
	void draw() const;
	void getBox(Edited_Box& outBox) const {
		assert(status == cuboid || status == square);
		
		glm::vec3 opposite_points[2];
		opposite_points[0] = control_points[0];
		opposite_points[1] = control_points[1];
		opposite_points[1][old_norm_axis] += control_points[2][old_norm_axis] - control_points[1][old_norm_axis];
		outBox.wextents = glm::abs(opposite_points[0] - opposite_points[1]) * 0.5f;
		outBox.wcenter = midpoint(opposite_points[0], opposite_points[1]);
		outBox.world_from_upright = glm::mat3();
		//Don't touch orientation it is unchanged by default
	}
};

struct Editor_Action {
	Component* edited;
  
	enum {
		del,
		add,
		move
	} kind;
};

struct Editor_Sandbox_Type : Sandbox {
	Editor_Input_Type input;
	ST world_from_axes;
	float wps_fly_speed;

	Box_Brush box_brush;
	
	Grid grid;
	Grid local_movement_grid;
	Rotational_Grid rgrid;

	//--Entities
	array<Component_Visible> drawables;
	enum Drawable_Kind {
		cube_kind,
		oct_kind,
		player_kind,
		drawable_count,
	} active_drawable;
 
	max_array<Editor_Action> actions;
	max_array<Editor_Action> undos;

	linked_array<Component_Visible> entities;
	linked_array<Edited_Box> boxes;
	linked_array<Light> lights;

	int selected_light;


	// For operations that can be tied to a specific axis (e.g. dragging, rotating)
	int locked_axis;
			
	enum DoingType {
		idle,
		drawing_box,
		free_dragging_box,
		axis_locked_dragging_box,
		rot_selection,
	} doing;

	enum SelectionKindType {
		none_selected,
		grid_selected,
		box_selected,
	} select_kind;
	fint iselected_box;

	//@todo get rid of this and make sure our console works without it
	enum Cam_Mode {
		locked,
		free,
	};
	Cam_Mode cam_mode;
	Cam_Mode old_cam_mode; // We have to disable free camera in ImGui, so we need this to maintain state when we return

	enum Orientation_Mode {
		euler,
		quat,
		mat,
	};
	Orientation_Mode orientation_mode;
	float temp_rot_single_angle;

	//@todo move to camera
	glm::vec3 get_control_ray_Dir() const;

	void init();
	void update(float dt);
	void render(float dt);
	bool switch_to();
	void switch_from();
	void update_during_break(float dt);	
	bool exec_console_command(const char* cmd);
};
