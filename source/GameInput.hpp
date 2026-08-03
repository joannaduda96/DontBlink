//@todo currently camera controls are hard coded, but we should be able to bind them
//@todo Dont use hard coded deadzones
//@todo take time into account where/if relevant
//@todo average inputs over a frame since we will take more than one input per frame
//@todo emulate mouse movement via joystick if mapped
//@todo error handling for winapi functions that return error codes
//@todo handle toggle keys like capslock
//@todo handle scroll wheel
//@todo make these use the proto definitions in GameSharedInput.hpp
//@todo re-add the game pad and analog controls in general

struct Digital_Control {
	fuint idig_map;
	fuint ianalog_map;
	float analog_threshold;
	bool was_down;

	bool is_down() const;
	bool was_pressed() const;
};

struct Analog_Control {
	fuint ipos_dig_map;
	fuint ineg_dig_map;
    fuint ianalog_map;

	float extent() const;
};

void handle_gui_input();

//---Controls for the game, not specific to a sandbox
struct Game_Digital_Control_Type {
    Digital_Control switch_layer;
    Digital_Control break_loop;
    Digital_Control step_loop;
    Digital_Control toggle_console;
	Digital_Control toggle_gui_mode;
};

struct Game_Input_Type {
    Game_Digital_Control_Type dig_controls;
};

struct Cursor {
	glm::vec2 screen_pos; //Position in OpenGL screen coordinates
	glm::vec2 accum_rot;  //Accumulated movement measured in radians, converted by the platform layer
	bool is_locked;
	bool was_locked;      //was locked last frame, used by the platform layer
};

//Input layout in buffers
//Digital Input
enum Digital_Control_Code : fuint {
	unmapped_control_code, //Reserve 0 to mean no mapping
	
	//Keyboard alphanumeric
	keyboard_alpha_start,
	keyboard_numeric_start = keyboard_alpha_start + 26,
	
	//Keyboard ImGui text edit keys
	keyboard_tab = keyboard_numeric_start + 10,
	keyboard_left,
	keyboard_right,
	keyboard_up,
	keyboard_down,	
	keyboard_page_up,
	keyboard_page_down,
	keyboard_home,
	keyboard_end,
	keyboard_insert,
	keyboard_delete,
	keyboard_backspace,
	keyboard_enter,
	keyboard_esc,

	//Keyboard Modifiers
	keyboard_super,
	keyboard_shift,
	keyboard_alt,
	keyboard_ctrl,

	//Keyboard Misc.
	keyboard_period,
	keyboard_comma,
	keyboard_caps_lock,
	keyboard_space,
	keyboard_slash,

	//Keyboard Function keys
	keyboard_function_start,
	keyboard_function_end = keyboard_function_start + 12,

	//Controller input
	controller_button_start,
	controller_dpad_up = controller_button_start,
	controller_dpad_down,
	controller_dpad_left,
	controller_dpad_right,
	controller_start,
	controller_back,
	controller_left_stick_down,
	controller_right_stick_down,
	controller_left_shoulder,
	controller_right_shoulder,
	controller_a, //X
	controller_b, //O
	controller_x, //Square
	controller_y, //Triangle
	controller_end = controller_y,

	//Mouse input
	mouse_start,
	mouse_left = mouse_start,
	mouse_right,  
	mouse_middle, 
	mouse_thumb1, 
	mouse_thumb2, 
	
	dig_input_count,
};

Digital_Control_Code keyboard_code(char unicode) {
	assert('A' > unicode || unicode > 'Z');
	if ('a' <= unicode && unicode <= 'z') {
		return (Digital_Control_Code)(keyboard_alpha_start + unicode - 'a');
	}
	if ('0' <= unicode && unicode <= '9') {
		return (Digital_Control_Code)(keyboard_numeric_start + unicode - '0');
	}
	if (unicode == ',') {
		return keyboard_comma;
	}
	if (unicode == '.') {
		return keyboard_period;
	}
	assert(unicode == '/');
	return keyboard_slash;
}

//Analog Input
enum Analog_Input_Index : fuint {
	controller_left_trigger = 1,
	controller_right_trigger,
	controller_left_stick_x,
	controller_left_stick_y,
	controller_right_stick_x,
	controller_right_stick_y,
	analog_input_count,
};
