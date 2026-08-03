//A layer for testing arbitrary quick code
//@rename Empty_
struct SandboxAnalogMap {
    fuint wsLeftForward;
    fuint daLeftRight;
    fuint eq;
};

struct SandboxDigMap {
    fuint z;
    fuint x;
    fuint c;
    fuint mouseLeft;
    fuint mouseRight;
    fuint space;
};

struct SandboxInputType {
    SandboxAnalogMap analogMap;
    SandboxDigMap digMap;
};

struct Empty_Sandbox_Type : Sandbox {
    SandboxInputType input;

	void init();
	void update(float dt);
	void render(float dt);
	bool switch_to();
	void switch_from();
	bool exec_console_command(const char* cmd);
};
