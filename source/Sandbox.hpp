//Shared by multiple game layers
//A layer/controller/driver of the game as a whole

//@todo make sandboxes have a separate render function
//@todo get rid of update_during_break
struct Sandbox {
	array<Digital_Control> dig_controls;
	array<Analog_Control> analog_controls;
	enum Kind_Type {
		sk_editor,	
		sk_physics,
		sk_mk_vis,
		sk_ai,
		sk_empty,
	} kind;
	float gui_time_since_last_input = 0.0f;

	void init();
	void update(float dt);
	void render(float dt);
	bool switch_to();
	void switch_from();
	bool exec_console_command(const char* cmd);
	
	//---Audio
	Source sources[SOURCES_PER_LAYER];

	// Initialize each source so it has OpenAL bindings
	void initSoundSources();
	Source* getFreeSource();  
	// Streams next chunk of each active sound
	void streamActiveSounds();
	void clearFinishedSounds();
	Source* playSound(Sound* sound);
};
