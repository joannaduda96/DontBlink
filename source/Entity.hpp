//The games component-entity system
//@rename Component_ID
typedef uint32 Entity_Id;

struct Component {
	Entity_Id id;
	bool is_removed;
};

//@todo rename _
struct Component_Visible : Component {
	Mesh* m;
	SRT transform;
	union {
		struct {
			Texture* albedo;
			Texture* normalMap;
			Texture* roughMap;
			Texture* aoMap;
		};

		Texture* textures[4];
	};


	//@rename inconsistent with our usual from
	//@todo maybe want to just start having xtype_from functions and overloading them with whatever type you give
	json to_json();
	void init_from_json(json& loadedEnt);
	
	//Binding requirements: mesh, shadeLight
	void draw(GLenum mode);
};

struct Component_Collider : Component {
	Collider* collision_body;
};

//@todo pull out the asston of constants in this structure
struct Entity_Player {
	// Outputs of these polynomials should live in the range of [0, 1] (i.e. a ratio)
	
	// This polynomial gives us the ratio of the current direction to the
	// new direction that we take when turning. It takes as input the player's
	// ratio of current speed to max speed.
	Polynomial_3 turn_resistance_ratio;

	// This polynomial lets us change how much we accelerate each frame based on
	// our current speed. It takes as input the player's ratio of current speed to max
	// speed and outputs what fraction of max acceleration we get this frame.
	Polynomial_3 accel_ratio;

	// Number of radians you move along the unit circle each tick
	float head_tilt_delta = pi / 40.f; 
	float max_head_tilt_bank = pi / 360.f;
	Sine_Func run_head_tilt_func;

	// Functions for head bob. You need two because the level and steepness
	// of the bob is different for top of a step vs bottom.
	// If input is in [0, run_jump_threshold], use run_jump_bob_func
	// If input is in [run_jump_threshold, full_run_cycle], use run_jump_bob_func
    // Increment input by run_bob_delta each frame
	// https://www.desmos.com/calculator/nqfu5lxaij to visualize
	Sine_Func run_jump_bob_func;
	Sine_Func run_land_bob_func;
	float run_jump_threshold = (8.f / 15.f) * pi;
	float full_run_cycle = (2.f / 3.f) * pi;
	float run_bob_delta = (1.f / 60.f) * pi;

	// Tunable constants, generated experimentally
	float max_jump_height = 16.736f;
	float time_to_jump_peak = 0.378f;
	float time_peak_to_floor = 0.45f;
	float jump_initial_vel; // Function of max jump height and time to peak
	float run_speed = 120.f;
	float base_walk_accel = 3.f;
	float to_peak_time_remaining = 0;
		
	Collider_Cylinder collision_body;

	glm::vec3 norm_standing_on;
	Collider* standing_on;

	//---Physical player pieces
	glm::vec3 force_accum;
	glm::vec3 accel;
	glm::vec3 vel;
	glm::vec3 pos;

	float inv_mass = 1.0f;
	
	enum Phys_State_Type : uint8 {
		falling,
		standing,
		jump_squat, //Initial jump animation
		jumping,
	} phys_state;
	
	void init() {
		// 10 - 8x^3
		turn_resistance_ratio.coefficients = glm::vec4(10.f, 0.f, 0.f, -8.f);
		
		// 1 - x^3
		accel_ratio.coefficients = glm::vec4(1.f, 0.0f, 0.0f, -1.f);

		// sin(15x/8)
		run_jump_bob_func.period = 15.f / 8.f;
		
		// .5 * sin(15x/2 - pi)
		run_land_bob_func.amp = .5f;
		run_land_bob_func.period = 15.f / 2.f;
		run_land_bob_func.phase_shift = pi;

		// sin(3x/2)
		run_head_tilt_func.period = 3.f / 2.f;

		collision_body.axis = std_axis(1);
		collision_body.half_height = 2.5f;
		collision_body.radius = 1.5f;
		collision_body.init();
	}
};
