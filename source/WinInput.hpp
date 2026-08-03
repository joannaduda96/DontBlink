//Windows input handling
//@todo figure out what to do about imgui here
void handle_mouse_move(int32 px_cursor_pos[2]) {
	fox_for (dim, 2) {
		//Get cursor position ranging from 0 to 1 with upper left origin
		game_state->cursor.screen_pos[dim] = (float)px_cursor_pos[dim]
			/ platform_state.game_window.px_size[dim];
		
		//Convert to OpenGL screen coordinates
		game_state->cursor.screen_pos[dim] = (game_state->cursor.screen_pos[dim] * 2.f - 1.f)
			* (dim ? -1.f : 1.f); //Y is inverted between windows and OpenGL screen coordinates
	}

	game_state->gui_context.IO.MousePos = ImVec2(px_cursor_pos[0], px_cursor_pos[1]);
}

//mmu = mouse move units, doesn't really matter what units these are in as long as we have a sensitivity setting
void handle_mouse_move_relative(int32 mmu_rel_motion[2]) {
	//Get rotation from cursor
	static const float radPerMMU = pi / 700.f;
	fox_for (dim, 2) {
		//If we move the mouse in X we need to rotate about the Y axis hence 1 - dim
		game_state->cursor.accum_rot[1 - dim] += (float)mmu_rel_motion[dim] * radPerMMU;
	}
}

// BUZZ BUZZ
// Takes in a number from 0.0f to 1.0f for each side
//@todo find a good place to put this
void vibrate(float left, float right, bool connected) {
	if (connected) {
		XINPUT_VIBRATION vibration;
		ZeroMemory(&vibration, sizeof(XINPUT_VIBRATION));
		vibration.wLeftMotorSpeed = (int)(left*65535.0f);
		vibration.wRightMotorSpeed = (int)(right*65535.0f);
		//@todo use the actively connected controller
		XInputSetState(0, &vibration);
	}
}

void update_input() {
	//Digital input
	constexpr fuint vk_alpha_start = 0x41;
	constexpr fuint vk_numeric_start = 0x30;
	auto win_key_down = [](uint32 virtual_key_code) {
		return (GetAsyncKeyState(virtual_key_code) & (1 << 15)) != 0;
	};
	auto& gui_io = game_state->gui_context.IO;
	
	fox_for (alpha, 26) {
		gui_io.KeysDown[keyboard_alpha_start + alpha] =
			win_key_down(vk_alpha_start + alpha);
	}
	fox_for (numeric, 10) {
		gui_io.KeysDown[keyboard_numeric_start + numeric] =
			win_key_down(vk_numeric_start + numeric);
	}

	//Fill key buffers for the gui, annotated with commentary on the windows constant names
	
	//ImGui text edit keys
	gui_io.KeysDown[keyboard_tab] = win_key_down(VK_TAB); //Ok very sensible
	gui_io.KeysDown[keyboard_left] = win_key_down(VK_LEFT);
	gui_io.KeysDown[keyboard_right] = win_key_down(VK_RIGHT);
	gui_io.KeysDown[keyboard_up] = win_key_down(VK_UP);
	gui_io.KeysDown[keyboard_down] = win_key_down(VK_DOWN);
	//Alright this is a little wierd but maybe they used to be called this on really old computers
	gui_io.KeysDown[keyboard_page_up] = win_key_down(VK_PRIOR);
	gui_io.KeysDown[keyboard_page_down] = win_key_down(VK_NEXT);
	//Ah good back to sensible territory
	gui_io.KeysDown[keyboard_home] = win_key_down(VK_HOME);
	gui_io.KeysDown[keyboard_end] = win_key_down(VK_END);
	gui_io.KeysDown[keyboard_insert] = win_key_down(VK_INSERT);
	gui_io.KeysDown[keyboard_delete] = win_key_down(VK_DELETE);
	//Okay usually these names are expanded not abbreviated but w/e
	gui_io.KeysDown[keyboard_backspace] = win_key_down(VK_BACK);
	//Kind of an older name, but well known, sure
	gui_io.KeysDown[keyboard_enter] = win_key_down(VK_RETURN);
	//I see we aren't abbreviating anymore?
	gui_io.KeysDown[keyboard_esc] = win_key_down(VK_ESCAPE);

	//Modifiers
	//These have left and right for obvious reasons
	gui_io.KeysDown[keyboard_super] = win_key_down(VK_LWIN);
	gui_io.KeysDown[keyboard_shift] = win_key_down(VK_LSHIFT);
	//You might think this is the application key, but no it's left alt
	gui_io.KeysDown[keyboard_alt] = win_key_down(VK_LMENU);
	gui_io.KeysDown[keyboard_ctrl] = win_key_down(VK_LCONTROL);

	//Other keyboard input
	//Ok what?
	gui_io.KeysDown[keyboard_period] = win_key_down(VK_OEM_PERIOD);
	gui_io.KeysDown[keyboard_comma] = win_key_down(VK_OEM_COMMA);
	//Since when was this ever called capital
	gui_io.KeysDown[keyboard_caps_lock] = win_key_down(VK_CAPITAL);
	gui_io.KeysDown[keyboard_space] = win_key_down(VK_SPACE);
	//IDEK
	gui_io.KeysDown[keyboard_slash] = win_key_down(VK_OEM_2);

	fox_for (ifunction, 12) {
		gui_io.KeysDown[keyboard_function_start + ifunction] = win_key_down(VK_F1 + ifunction);
	}


	WORD controller_button_bitmasks[] = {
		0x0001,
		0x0002,
		0x0004,
		0x0008,
		0x0010,
		0x0020,
		0x0040,
		0x0080,
		0x0100,
		0x0200,
		//For some reason here it stops multiplying by 2 hence why we have to have this
		//Could have 2 loops but meh
		0x1000,
		0x2000,
		0x4000,
		0x8000
	};
	if (platform_state.gamepad) {
		fox_for (icontroller_button, controller_end - controller_button_start + 1) {
			gui_io.KeysDown[controller_button_start + icontroller_button] =
				(controller_button_bitmasks[icontroller_button] & platform_state.gamepad->wButtons);
		}
	}

	gui_io.KeysDown[mouse_left] = win_key_down(VK_LBUTTON);
	gui_io.KeysDown[mouse_right] = win_key_down(VK_RBUTTON);
	gui_io.KeysDown[mouse_middle] = win_key_down(VK_MBUTTON);
	gui_io.KeysDown[mouse_thumb1] = win_key_down(VK_XBUTTON1);
	gui_io.KeysDown[mouse_thumb2] = win_key_down(VK_XBUTTON2);

	//Analog input
	if (platform_state.gamepad) {
		game_state->analog_input[controller_left_trigger] = (float)platform_state.gamepad->bLeftTrigger
			/ std::numeric_limits<uint8>::max();
		game_state->analog_input[controller_right_trigger] = (float)platform_state.gamepad->bRightTrigger
			/ std::numeric_limits<uint8>::max();
		game_state->analog_input[controller_left_stick_x] = (float)platform_state.gamepad->sThumbLX
			/ std::numeric_limits<int16>::max();
		game_state->analog_input[controller_left_stick_y] = (float)platform_state.gamepad->sThumbLY
			/ std::numeric_limits<int16>::max();
		game_state->analog_input[controller_right_stick_x] = (float)platform_state.gamepad->sThumbRX
			/ std::numeric_limits<int16>::max();
		game_state->analog_input[controller_right_stick_y] = (float)platform_state.gamepad->sThumbRY
			/ std::numeric_limits<int16>::max();
	}
}
