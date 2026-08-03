//Spader's AI sandbox meant to eventually be a boid's simulator
struct AI_Sandbox_Type : Sandbox {
	//@todo spader fill out this class
	
	void init();
	void update(float dt);
	void render(float dt);
	bool switch_to();
	void switch_from();
	bool exec_console_command(const char* cmd);
};
