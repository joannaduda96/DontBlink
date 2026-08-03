bool Digital_Control::is_down() const {
	return (idig_map && game_state->gui_context.IO.KeysDown[idig_map])
		|| (ianalog_map && game_state->analog_input[ianalog_map] > analog_threshold);
}
			
bool Digital_Control::was_pressed() const {
	return is_down() && !was_down;
}

float Analog_Control::extent() const {
	auto pos_dig_down = game_state->gui_context.IO.KeysDown[ipos_dig_map];
	auto neg_dig_down = game_state->gui_context.IO.KeysDown[ineg_dig_map];
	if (pos_dig_down && neg_dig_down) {
		return 0.0f;
	} else if (pos_dig_down) {
		return 1.0f;
	} else if (neg_dig_down) {
		return -1.0f;
	} else {
		return game_state->analog_input[ianalog_map];
	}
}

void handle_gui_input() {
	auto& gui_io = game_state->gui_context.IO;
	auto gui_key_was_pressed = [&](Digital_Control_Code keyboard_button) {
		return gui_io.KeysDown[keyboard_button]
		    && !game_state->imgui_was_down[keyboard_button];
	};

	//Keyboard alphanumeric
	fox_for (alpha, 26) {
		auto keyboard_button_unicode = 'a' + alpha;
		if (gui_key_was_pressed(keyboard_code(keyboard_button_unicode))) {
			gui_io.AddInputCharacter(keyboard_button_unicode);
		}
	}
	fox_for (num, 10) {
		auto keyboard_button_unicode = '0' + num;
		if (gui_key_was_pressed(keyboard_code(keyboard_button_unicode))) {
			gui_io.AddInputCharacter(keyboard_button_unicode);
		}
	}

	//Period
	if (gui_key_was_pressed(keyboard_code('.'))) {
		gui_io.AddInputCharacter('.');
	}

	//Modifiers
	gui_io.KeyCtrl = gui_io.KeysDown[keyboard_ctrl];
	gui_io.KeyShift = gui_io.KeysDown[keyboard_shift];
	gui_io.KeyAlt = gui_io.KeysDown[keyboard_alt];
	gui_io.KeySuper = gui_io.KeysDown[keyboard_super];

	//Mouse buttons
	fox_for (imouse_button, 5) {
		gui_io.MouseDown[imouse_button] = gui_io.KeysDown[mouse_start + imouse_button];
	}
}
