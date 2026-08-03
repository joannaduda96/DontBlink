//Do not delete, I need to move some stuff from this elsewhere
//A layer purely for testing code
struct Mk_Vis_Analog_Controls_Type {
	Analog_Control ws_left_forward;
	Analog_Control da_left_right;
	Analog_Control eq;
};

struct Mk_Vis_Digital_Controls_Type {
	Digital_Control z;
	Digital_Control x;
	Digital_Control c;
	Digital_Control mouse_left;
	Digital_Control mouse_right;
	Digital_Control space;
};

struct Mk_Vis_Input_Type {
	Mk_Vis_Analog_Controls_Type analog_controls;
	Mk_Vis_Digital_Controls_Type dig_controls;
};

constexpr fuint sphere_dirs_res = 35;
glm::vec3 point_cloud_buf[sphere_dirs_res * sphere_dirs_res];

struct Mk_Vis_Sandbox_Type : Sandbox {
	Mk_Vis_Input_Type input;
	Collider_Cylinder cyl;
	Collider_Box box;
	glm::vec3 simplex_b[4];
	max_array<glm::vec3> simplex;
	glm::vec3 search_dir;
	glm::vec3 last_search_dir;
	bool update_simplex;
	max_array<glm::vec3> point_cloud;
	GLuint point_cloud_buffer;
	glm::vec3 closest_point;
	glm::vec3 out_sep_dir;
	glm::vec3 support;
	float out_separation;
	enum terminated_type {
		not_terminated,
		duplicate_points,
		deep_collision,
		no_collision,
	} terminated;

	void init();
	void update(float dt);
	void render(float dt);
	bool switch_to();
	void switch_from();
	bool exec_console_command(const char* cmd);
};
