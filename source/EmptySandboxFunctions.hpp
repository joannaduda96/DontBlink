void Empty_Sandbox_Type::init() {
	analog_controls = array_from_uniform_struct<Analog_Control>(input.analogMap);
	dig_controls = array_from_uniform_struct<Digital_Control>(input.digMap);
}

bool Empty_Sandbox_Type::switch_to() {
	//Do nothing
	return false;
}

void Empty_Sandbox_Type::update(float dt) {
	//Do nothing
	(void)dt;
}

void Empty_Sandbox_Type::render(float dt) {
	//Do nothing
	(void)dt;
}

void Empty_Sandbox_Type::switch_from() {
	//Do nothing
}

bool Empty_Sandbox_Type::exec_console_command(const char* cmd) {
	//No console commands
	(void)cmd;
	return false;
}
