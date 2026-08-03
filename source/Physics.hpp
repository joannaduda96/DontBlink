//The layer for testing physics/movement
//@rename _s
struct Physics_Analog_Controls_Type {
	Analog_Control move_forward;
	Analog_Control move_right;
};

struct Physics_Digital_Controls_Type {
	Digital_Control move_forward;
	Digital_Control move_right;
	Digital_Control blink;
	Digital_Control jump;
	Digital_Control toggle_console;
	Digital_Control toggle_cursor;
};

struct Physics_Input_Type {
	Physics_Analog_Controls_Type analog_controls;
	Physics_Digital_Controls_Type dig_controls;
};

struct Physics_Sandbox_Type : public Sandbox {
	Physics_Input_Type input;

	Entity_Player player;
	linked_array<Collider_Box> world;
	linked_array<Light> lights;

	//---Tunable constants
	glm::vec3 gravity;            // Calculated as a function of player's jump paramters
	float standable_angle; 	  //Angle from true up axis that qualifies a collider as being stand-on-able
	float wps_air_walk_speed;   	  //Acceleration from walking while in the air							   
	float fric_scale_while_stopping; //Coefficient of friction for our colliders
	float fric_scale_while_moving;   //Coefficient of friction while walking in some direction
	float inv_walk_accel_time;       //1 / number of ticks it takes to accelerate to full walk speed
	float base_vel_dampen; //@todo implement these and @remove dampen or vice versa
	float high_vel_dampen;
	float collision_margin; //@todo use the margin in Collider instead? @robustness tweak this so we never fall through the world
	float collision_resting_distance;
	//We move colliding objects this percentage
	//of the way from being just within the collision margin
	float collision_resolution_percent; 
	fuint ticks = 0;
	float closest_distance_to_collider;
	fuint iclosest_collider;
	float dampen;

	void init();
	void update(float dt);
	void render(float dt);
	bool switch_to();
	void switch_from();
	bool exec_console_command(const char* cmd);
};
