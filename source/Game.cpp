//The game segment which is segregated from the platform section
//The game is divided into sandboxes and switches among them
//@todo make the cursor have a global locked/unlocked and add a button to the game controls
//@todo make update_during_break always have a fixed function instead of being a separate function pointer

struct Game_State_Type;
Game_State_Type* game_state;
#define db_game_segment
#include "SharedIncludes.hpp"

//Switch to next active (switch_to returns true) sandbox
void switch_sandbox() {
	while (true) {
		game_state->iactive_sandbox = (game_state->iactive_sandbox + 1) % game_state->all_sandboxes.len;
		if (game_state->all_sandboxes[game_state->iactive_sandbox]->switch_to()) {
			break;
		}
	}
}

//OpenGL debug diagnostic callback
//When they are warnings or errors from OpenGL that we care about
//this will output them to the log
void __stdcall dbGLDebugMessageCallback(GLenum source,
	GLenum type,
	GLuint id,
	GLenum severity,
	GLsizei length,
	const GLchar *message,
	const void *userParam) {
	(void)userParam;

	switch (id) {
	case 131169: // The driver allocated storage for renderbuffer
		return;
	case 131185: // glBufferData
		return;
	case 481131: // buffer info
		return;
	case 131184: // buffer info
		return;
	}

	stack_str debug_msg;
	auto ta = use_as_array(game_state->heap_stack, debug_msg);

	write_str(debug_msg, "OpenGL Debug Message: ");
	const_str glMsg;
	glMsg.b = message;
	glMsg.len = length;
	write_str(debug_msg, glMsg);
	write_str(debug_msg, "\nSource: ");
	switch (source) {
	case GL_DEBUG_SOURCE_API:
		write_str(debug_msg, "API");
		break;
	case GL_DEBUG_SOURCE_WINDOW_SYSTEM:
		write_str(debug_msg, "Window System");
		break;
	case GL_DEBUG_SOURCE_SHADER_COMPILER:
		write_str(debug_msg, "Shader Compiler");
		break;
	case GL_DEBUG_SOURCE_THIRD_PARTY:
		write_str(debug_msg, "Third Party");
		break;
	case GL_DEBUG_SOURCE_APPLICATION:
		write_str(debug_msg, "Application");
		break;
	case GL_DEBUG_SOURCE_OTHER:
		write_str(debug_msg, "Other");
		break;
	}

	write_str(debug_msg, "\nType: ");
	switch (type) {
	case GL_DEBUG_TYPE_ERROR:
		write_str(debug_msg, "Error");
		break;
	case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR:
		write_str(debug_msg, "Deprecated Behaviour");
		break;
	case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:
		write_str(debug_msg, "Undefined Behaviour");
		break;
	case GL_DEBUG_TYPE_PORTABILITY:
		write_str(debug_msg, "Portability");
		break;
	case GL_DEBUG_TYPE_PERFORMANCE:
		write_str(debug_msg, "Performance");
		break;
	case GL_DEBUG_TYPE_MARKER:
		write_str(debug_msg, "Marker");
		break;
	case GL_DEBUG_TYPE_PUSH_GROUP:
		write_str(debug_msg, "Push Group");
		break;
	case GL_DEBUG_TYPE_POP_GROUP:
		write_str(debug_msg, "Pop Group");
		break;
	case GL_DEBUG_TYPE_OTHER:
		write_str(debug_msg, "Other");
		break;
	}

	write_str(debug_msg, "\nID: ");
	write_uint(debug_msg, id);

	write_str(debug_msg, "\nSeverity: ");
	switch (severity) {
	case GL_DEBUG_SEVERITY_HIGH:
		write_str(debug_msg, "High");
		break;
	case GL_DEBUG_SEVERITY_MEDIUM:
		write_str(debug_msg, "Medium");
		break;
	case GL_DEBUG_SEVERITY_LOW:
		write_str(debug_msg, "Low");
		break;
	case GL_DEBUG_SEVERITY_NOTIFICATION:
		write_str(debug_msg, "Notification");
		break;
	}

	write_str(debug_msg, "\n\n");
	game_state->log.write_str(const_str(debug_msg.elems));
	game_state->heap_stack.restore(ta);
}

init_game_proto(init_game) {
	//---Load OpenGL procedure pointers
	//load_gl_proc is defined in PlatformShared
	load_gl_proc(PFNGLCREATEPROGRAMPROC, glCreateProgram);
	load_gl_proc(PFNGLCREATESHADERPROC, glCreateShader);
	load_gl_proc(PFNGLSHADERSOURCEPROC, glShaderSource);
	load_gl_proc(PFNGLCOMPILESHADERPROC, glCompileShader);
	load_gl_proc(PFNGLGETSHADERIVPROC, glGetShaderiv);
	load_gl_proc(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog);
	load_gl_proc(PFNGLATTACHSHADERPROC, glAttachShader);
	load_gl_proc(PFNGLLINKPROGRAMPROC, glLinkProgram);
	load_gl_proc(PFNGLGETPROGRAMIVPROC, glGetProgramiv);
	load_gl_proc(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog);
	load_gl_proc(PFNGLDELETEPROGRAMPROC, glDeleteProgram);
	load_gl_proc(PFNGLDETACHSHADERPROC, glDetachShader);
	load_gl_proc(PFNGLDELETESHADERPROC, glDeleteShader);
	load_gl_proc(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays);
	load_gl_proc(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation);
	load_gl_proc(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray);
	load_gl_proc(PFNGLDISABLEVERTEXATTRIBARRAYPROC, glDisableVertexAttribArray);
	load_gl_proc(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer);
	load_gl_proc(PFNGLDELETEVERTEXARRAYSPROC, glDeleteVertexArrays);
	load_gl_proc(PFNGLUSEPROGRAMPROC, glUseProgram);
	load_gl_proc(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray);
	load_gl_proc(PFNGLGENBUFFERSPROC, glGenBuffers);
	load_gl_proc(PFNGLDELETEBUFFERSPROC, glDeleteBuffers);
	load_gl_proc(PFNGLBUFFERDATAPROC, glBufferData);
	load_gl_proc(PFNGLBUFFERSUBDATAPROC, glBufferSubData);
	load_gl_proc(PFNGLBINDBUFFERPROC, glBindBuffer);
	load_gl_proc(PFNGLBLENDEQUATIONPROC, glBlendEquation);
	load_gl_proc(PFNGLACTIVETEXTUREPROC, glActiveTexture);
	load_gl_proc(PFNGLBINDATTRIBLOCATIONPROC, glBindAttribLocation);
	load_gl_proc(PFNGLTEXSTORAGE2DPROC, glTexStorage2D);
	load_gl_proc(PFNGLTEXIMAGE3DPROC, glTexImage3D);
	load_gl_proc(PFNGLDEBUGMESSAGECALLBACKARBPROC, glDebugMessageCallbackARB);
	load_gl_proc(PFNGLDEBUGMESSAGECONTROLPROC, glDebugMessageControl);
	load_gl_proc(PFNGLUNIFORMMATRIX4FVPROC, glUniformMatrix4fv);
	load_gl_proc(PFNGLUNIFORMMATRIX3FVPROC, glUniformMatrix3fv);
	load_gl_proc(PFNGLUNIFORM2FVPROC, glUniform2fv);
	load_gl_proc(PFNGLUNIFORM3FVPROC, glUniform3fv);
	load_gl_proc(PFNGLUNIFORM4FVPROC, glUniform4fv);
	load_gl_proc(PFNGLUNIFORM1UIPROC, glUniform1ui);
	load_gl_proc(PFNGLUNIFORM1IPROC, glUniform1i);
	load_gl_proc(PFNGLUNIFORM1FPROC, glUniform1f);
	load_gl_proc(PFNGLGETATTRIBLOCATIONPROC, glGetAttribLocation);
	load_gl_proc(PFNGLBINDSAMPLERPROC, glBindSampler);
	load_gl_proc(PFNGLBLENDEQUATIONSEPARATEPROC, glBlendEquationSeparate);
	load_gl_proc(PFNGLBLENDFUNCSEPARATEPROC, glBlendFuncSeparate);
	
	//---Global OpenGL settings
	//set debug callback
	GLint flags;
	glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
	if (flags & GL_CONTEXT_FLAG_DEBUG_BIT) {
		glEnable(GL_DEBUG_OUTPUT);
		glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
		glDebugMessageCallbackARB(dbGLDebugMessageCallback, nullptr);
		glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
	}
				
	glClearColor(eigengrau_color[0], eigengrau_color[1], eigengrau_color[2], 1.0f);
	glViewport(0, 0, 1280, 720);
	glPointSize(10.0f);
	
	GLuint vertexArray;
	glGenVertexArrays(1, &vertexArray);
	glBindVertexArray(vertexArray);
	
	//---GUI initialization
	new (&game_state->gui_context) ImGuiContext;
	new (&game_state->gui_FontAtlas) ImFontAtlas;
	ImGui::SetCurrentContext(&game_state->gui_context);
	auto& gui_io = game_state->gui_context.IO;
	gui_io.DisplaySize = ImVec2(1280.f, 720.f);
	gui_io.Fonts = &game_state->gui_FontAtlas;
	gui_io.KeyMap[ImGuiKey_Tab] = keyboard_tab;
	gui_io.KeyMap[ImGuiKey_LeftArrow] = keyboard_left;
	gui_io.KeyMap[ImGuiKey_RightArrow] = keyboard_right;
	gui_io.KeyMap[ImGuiKey_UpArrow] = keyboard_up;
	gui_io.KeyMap[ImGuiKey_DownArrow] = keyboard_down;
	gui_io.KeyMap[ImGuiKey_PageUp] = keyboard_page_up;
	gui_io.KeyMap[ImGuiKey_PageDown] = keyboard_page_down;
	gui_io.KeyMap[ImGuiKey_Home] = keyboard_home;
	gui_io.KeyMap[ImGuiKey_End] = keyboard_end;
	gui_io.KeyMap[ImGuiKey_Insert] = keyboard_insert;
	gui_io.KeyMap[ImGuiKey_Delete] = keyboard_delete;
	gui_io.KeyMap[ImGuiKey_Backspace] = keyboard_backspace;
	gui_io.KeyMap[ImGuiKey_Enter] = keyboard_enter;
	gui_io.KeyMap[ImGuiKey_Escape] = keyboard_esc;
	gui_io.RenderDrawListsFn = ImGuiRenderDrawLists;
	ImGuiCreateDeviceObjects();
	ImGui::StyleColorsClassic();
    
	//---Camera initialization
	game_state->cam.set_perspective_projection(glm::radians(100.f), //radFovX
	                                           9.f / 16.f);		//1 / aspect ratio


	//---Asset initialization
	//Assimp initialization
	new(&game_state->imp) Assimp::Importer;
	//@todo move all of the asset loading to the layers which use those assets
	game_state->asset_table.init();
	
	//---Shader initialization
	//@rename _
	static const_str shade_pos_color_uniform_names[] = {
		"M",
		"VP",
	};
	Shader_Info shade_pos_color_info = {};
	shade_pos_color_info.names[0] = "Shaders/PosColor.vs";
	shade_pos_color_info.names[2] = "Shaders/PosColor.fs";
	shade_pos_color_info.uniform_names = shade_pos_color_uniform_names;
	shade_pos_color_info.vert_attrib_count = 1;
	game_state->shade_pos_color = &game_state->asset_table.get_shader(shade_pos_color_info);
	
	static const_str shade_solid_uniform_names[] = {
		"M",
		"VP",
		"color",
	};
	Shader_Info shade_solid_info = {};
	shade_solid_info.names[0] = "Shaders/Solid.vs";
	shade_solid_info.names[2] = "Shaders/Solid.fs";
	shade_solid_info.uniform_names = shade_solid_uniform_names;
	shade_solid_info.vert_attrib_count = 1;
	game_state->shade_solid = &game_state->asset_table.get_shader(shade_solid_info);

	static const_str shade_circle_uniform_names[] = {
		"M",
		"VP",
		"color",
		"countVerts",
	};
	Shader_Info shade_circle_info = {};
	shade_circle_info.names[0] = "Shaders/Circle.vs";
	shade_circle_info.names[1] = "Shaders/Circle.gs";
	shade_circle_info.names[2] = "Shaders/Solid.fs";
	shade_circle_info.uniform_names = shade_circle_uniform_names;
	shade_circle_info.vert_attrib_count = 1;
	game_state->shade_circle = &game_state->asset_table.get_shader(shade_circle_info);

	static const_str shade_light_uniform_names[] = {
		"M",
		"VP",
		"dl[0].color",
		"dl[0].dir",
		"dl[0].intensity",
		"l[0].color",
		"l[0].pos",
		"l[0].intensity",
		"l[1].color",
		"l[1].pos",
		"l[1].intensity",
		"cameraPos",
		"cameraDir",
		"albedoSampler",
		"normalSampler",
		"roughnessSampler",
		"aoSampler",
	};
	Shader_Info shade_light_info = {};
	shade_light_info.names[0] = "Shaders/Lighting.vs";
	shade_light_info.names[2] = "Shaders/Lighting.fs";
	shade_light_info.uniform_names = shade_light_uniform_names;
	shade_light_info.vert_attrib_count = 5;
	game_state->shade_light = &game_state->asset_table.get_shader(shade_light_info);

	static const_str shade_lamp_uniform_names[] = {
		"M",
		"VP",
		"color",
	};
	Shader_Info shade_lamp_info;
	shade_lamp_info.names[0] = "Shaders/LampShader.vs";
	shade_lamp_info.names[2] = "Shaders/LampShader.fs";
	shade_lamp_info.uniform_names = shade_lamp_uniform_names;
	shade_lamp_info.vert_attrib_count = 1;
	game_state->shade_lamp = &game_state->asset_table.get_shader(shade_lamp_info);

	static const_str shade_textured_uniform_names[] = {
		"M",
		"VP",
		"N",
		"sampler",
		"lights[0].pos",
		"lights[0].intensity",
		"lights[0].visible",
		"lights[1].pos",
		"lights[1].intensity",
		"lights[1].visible",
		"lights[2].pos",
		"lights[2].intensity",
		"lights[2].visible",
	};
	Shader_Info shade_textured_info = {};
	shade_textured_info.names[0] = "Shaders/Textured.vs";
	shade_textured_info.names[2] = "Shaders/Textured.fs";
	shade_textured_info.uniform_names = shade_textured_uniform_names;
	shade_textured_info.vert_attrib_count = 3;
	game_state->shade_textured = &game_state->asset_table.get_shader(shade_textured_info);
	
	static const_str normal_visualizer_uniform_names[] = {
		"M",
		"VP",
		"N",
		"color"
	};
	Shader_Info normal_visualizer_info = {};
	normal_visualizer_info.names[0] = "Shaders/NormalVisualizer.vs";
	normal_visualizer_info.names[1] = "Shaders/NormalVisualizer.gs";
	normal_visualizer_info.names[2] = "Shaders/NormalVisualizer.fs";
	normal_visualizer_info.uniform_names = normal_visualizer_uniform_names;
	normal_visualizer_info.vert_attrib_count = 3;
	game_state->normal_visualizer = &game_state->asset_table.get_shader(normal_visualizer_info);
    
	//---Mesh initialization
	game_state->point_mesh = &game_state->asset_table.add_mesh_from_arrays("point",
		 point_verts,
		 array<const float>(),
		 point_indices);
	game_state->line_mesh = &game_state->asset_table.add_mesh_from_arrays("line",
		line_verts,
		array<const float>(),
		line_indices);
	game_state->axes_mesh = &game_state->asset_table.add_mesh_from_arrays("axes",
		axes_verts,
		array<const float>(),
		line_indices);
	game_state->square_mesh = &game_state->asset_table.add_mesh_from_arrays("square",
		  square_verts,
		  array<const float>(),
		  square_indices);
	game_state->cube_mesh = &game_state->asset_table.get_mesh("models/cube.fbx");
	game_state->sphere_mesh = &game_state->asset_table.get_mesh("models/sphere.fbx");
	game_state->cylinder_mesh = &game_state->asset_table.get_mesh("models/cylinder.fbx");
	game_state->ring_mesh = &game_state->asset_table.get_mesh("models/ring.fbx");

	//Generate openGL buffers and push data to them
	GLuint bufs[2];
	glGenBuffers(2, bufs);
	game_state->mesh_vertex_buffer = bufs[0];
	game_state->mesh_element_buffer = bufs[1];
	bind_mesh_buffers();
	game_state->asset_table.send_gpu_meshes();

	//---Texture initialization
	//@todo move this to platform layer
	game_state->brick = &game_state->asset_table.get_texture("textures/brick_albedo.png");
	game_state->ohbaby = &game_state->asset_table.get_texture("textures/ohbaby.png");
	game_state->wood = &game_state->asset_table.get_texture("textures/wood_albedo.jpg");
	game_state->asset_table.send_gpu_textures();
	
	//---Audio initialization
	// Setup OpenAL internals
	if (ALCdevice *device = alcOpenDevice(NULL)) {
		if (ALCcontext *context = alcCreateContext(device, NULL)) {
			alcMakeContextCurrent(context);
		} else {
			game_state->log.write_str("ALC context opening failed");
			game_state->platform_error_exit("Failed to initialize audio subsystem!");
		}
	} else {
		game_state->log.write_str("ALC device opening failed");
		game_state->platform_error_exit("Failed to initialize audio subsystem!");
	}

	//---Console initialization
	game_state->console.init();
	
	//---Controls initialization
	game_state->game_input = {};
	game_state->game_input.dig_controls.switch_layer.idig_map = keyboard_code('l');
	game_state->game_input.dig_controls.break_loop.idig_map = keyboard_code('b');
	game_state->game_input.dig_controls.step_loop.idig_map = keyboard_code('m');
	game_state->game_input.dig_controls.toggle_console.idig_map = keyboard_ctrl;
	game_state->game_input.dig_controls.toggle_gui_mode.idig_map = keyboard_function_start;

	//---Physics
	game_state->physics.input = {};
	game_state->physics.input.analog_controls.move_forward.ipos_dig_map = keyboard_code('w');
	game_state->physics.input.analog_controls.move_right.ipos_dig_map = keyboard_code('d');
	
	game_state->physics.input.analog_controls.move_forward.ineg_dig_map = keyboard_code('s');
	game_state->physics.input.analog_controls.move_right.ineg_dig_map = keyboard_code('a');
	
	game_state->physics.input.analog_controls.move_right.ianalog_map = controller_left_stick_x;
	game_state->physics.input.analog_controls.move_forward.ianalog_map = controller_left_stick_y;

	game_state->physics.input.dig_controls.blink.idig_map = mouse_right;
	game_state->physics.input.dig_controls.jump.idig_map = keyboard_space;
	
	game_state->physics.input.dig_controls.toggle_console.idig_map = keyboard_ctrl;
	game_state->physics.input.dig_controls.toggle_cursor.idig_map = keyboard_caps_lock;

	//---Editor 
	game_state->editor.input = {};
	game_state->editor.input.analog_controls.move_forward.ipos_dig_map = keyboard_code('w');
	game_state->editor.input.analog_controls.move_right.ipos_dig_map = keyboard_code('d');
	
	game_state->editor.input.analog_controls.move_forward.ineg_dig_map = keyboard_code('s');
	game_state->editor.input.analog_controls.move_right.ineg_dig_map = keyboard_code('a');
	
	game_state->editor.input.analog_controls.move_forward.ianalog_map = controller_left_stick_y;
	game_state->editor.input.analog_controls.move_right.ianalog_map = controller_left_stick_x;
	
	game_state->editor.input.dig_controls.select.idig_map = mouse_left;
	game_state->editor.input.dig_controls.draw_box.idig_map = mouse_right;
    
	game_state->editor.input.dig_controls.create_entity.idig_map = keyboard_code('b');
	game_state->editor.input.dig_controls.next_drawable.idig_map = keyboard_tab;
	game_state->editor.input.dig_controls.undo.idig_map = keyboard_code('u');
	game_state->editor.input.dig_controls.redo.idig_map = keyboard_code('y');
	game_state->editor.input.dig_controls.cancel.idig_map = keyboard_esc;
	game_state->editor.input.dig_controls.rot_selected.idig_map = keyboard_code('r');
	game_state->editor.input.dig_controls.remove.idig_map = keyboard_code('t');
	
	game_state->editor.input.dig_controls.show_console.idig_map = keyboard_ctrl;
	
	//Axes
	game_state->editor.input.dig_controls.select_axis[0].idig_map = keyboard_code('z');
	game_state->editor.input.dig_controls.select_axis[1].idig_map = keyboard_code('x');
	game_state->editor.input.dig_controls.select_axis[2].idig_map = keyboard_code('c');

	//---Minkowski Visualizer
	game_state->mk_vis.input = {};
	game_state->mk_vis.input.analog_controls.ws_left_forward.ipos_dig_map = keyboard_code('w');
	game_state->mk_vis.input.analog_controls.da_left_right.ipos_dig_map = keyboard_code('d');
	
	game_state->mk_vis.input.analog_controls.ws_left_forward.ineg_dig_map = keyboard_code('s');
	game_state->mk_vis.input.analog_controls.da_left_right.ineg_dig_map = keyboard_code('a');

	game_state->mk_vis.input.analog_controls.eq.ineg_dig_map = keyboard_code('q');
	game_state->mk_vis.input.analog_controls.eq.ipos_dig_map = keyboard_code('e');

	game_state->mk_vis.input.analog_controls.da_left_right.ianalog_map = controller_left_stick_x;
	game_state->mk_vis.input.analog_controls.ws_left_forward.ianalog_map = controller_left_stick_y;

	game_state->mk_vis.input.dig_controls.z.idig_map = keyboard_code('z');
	game_state->mk_vis.input.dig_controls.x.idig_map = keyboard_code('x');
	game_state->mk_vis.input.dig_controls.c.idig_map = keyboard_code('c');
	game_state->mk_vis.input.dig_controls.mouse_left.idig_map = mouse_left;
	game_state->mk_vis.input.dig_controls.mouse_right.idig_map = mouse_right;
	game_state->mk_vis.input.dig_controls.space.idig_map = keyboard_space;

#if 0
	//---Algorithm initialization
	generate_perlin_constants();
#endif
	
	//---Sandbox system initialization
	game_state->editor.kind = Sandbox::sk_editor;
	game_state->physics.kind = Sandbox::sk_physics;
	game_state->mk_vis.kind = Sandbox::sk_mk_vis;
	game_state->ai_sandbox.kind = Sandbox::sk_ai;
	game_state->empty_sandbox.kind = Sandbox::sk_empty;
	game_state->all_sandboxes = game_state->all_sandboxes_b;
	game_state->all_sandboxes[0] = &game_state->editor;
	game_state->all_sandboxes[1] = &game_state->physics;
	game_state->all_sandboxes[2] = &game_state->mk_vis;
	game_state->all_sandboxes[3] = &game_state->ai_sandbox;
	game_state->all_sandboxes[4] = &game_state->empty_sandbox;
	fox_for (isandbox, game_state->all_sandboxes.len) {
		game_state->all_sandboxes[isandbox]->init();
	}
	game_state->iactive_sandbox = (fuint)-1;
	switch_sandbox();

	//---Serialization initialization
	new(&game_state->json_game_data.editor) json;
	new(&game_state->json_game_data.mesh_addrs) json;
	new(&game_state->json_game_data.tex_addrs) json;
	
	//---Other constant initialization
	game_state->spt = 1.0f / 120.0f; //seconds per tick
	game_state->loop_mode = Game_State_Type::fixed_time; //@todo pull this enum out so we don't have to access thru this namespace
}

//run_game definition, called by the platform segment
//updates and renders the game as appropriate then returns to the platform segment
run_game_proto(run_game) {
	auto& active_sandbox = *game_state->all_sandboxes[game_state->iactive_sandbox];
	static float saccum_last_update = 0.0f;
	static bool show_console = false;

	// This function gets run once we can actually to go to next frame
	auto update_and_render = [&](bool render_only) {
		saccum_last_update = saccum;

		//---Handle input
		// There are two cases we want to reset the control buffers:
		// 1. ImGui wants the input. We fill in its fields and then reset buffers so game can't read it when it shouldn't
		// 2. The game has read the input and the frame is other.
		// We only want one of these to happen, so here is a flag to do that
		bool should_reset_controls = true;

		// The flag on these calls overrides whether the GUI wants input, making them true global
		// Toggles 'gui mode'. ImGui gets all inputs, and the game reads an empty buffer for input!
		if (game_state->game_input.dig_controls.toggle_gui_mode.was_pressed()) {
			// Cursor has to be free in GUI mode so we can click stuff. Default to locked cursor with no GUI 
			// @future Remember the last mode we had selected
			game_state->gui_mode = !game_state->gui_mode;
			game_state->cursor.is_locked = !game_state->gui_mode;
			zero(game_state->cursor.accum_rot); //Make sure we don't jerk the camera
		}

		if (game_state->cursor.is_locked) {
			//Always rotate the camera if the cursor is locked, works even while in break mode
			game_state->cam.rotate(game_state->cursor.accum_rot);
			zero(game_state->cursor.accum_rot);
		}

		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		ImGui::NewFrame();


		// Now, figure out where the input is going (game or GUI)
		// Start by resetting ImGui's 'do-something' inputs
		auto& gui_io = game_state->gui_context.IO;
		zero(gui_io.MouseDown);
		gui_io.ClearInputCharacters();

		// Lambda to clear the control buffers and appropriately set was_down
		// There are two places we could use this code [see top of function], so it must be a lambda
		auto reset_control_buffers = [&gui_io, &active_sandbox, &should_reset_controls]() {
			auto game_dig_controls = array_from_uniform_struct<Digital_Control>(game_state->game_input.dig_controls);
			//Was down for game, active sandbox, and gui
			fox_for(idig, game_dig_controls.len) {
				game_dig_controls[idig].was_down = game_dig_controls[idig].is_down();
			}
			fox_for(idig, active_sandbox.dig_controls.len) {
				active_sandbox.dig_controls[idig].was_down = active_sandbox.dig_controls[idig].is_down();
			}
			memcpy(game_state->imgui_was_down, gui_io.KeysDown, sizeof game_state->imgui_was_down);
			zero(gui_io.KeysDown);
			zero(game_state->analog_input);

			should_reset_controls = false;
		};

		// If we're in gui mode, give ImGui its information (e.g. AddInputCharacter)
		if (game_state->gui_mode) {
			handle_gui_input();
			// Then, clear the input buffer so the game sees nothing
			reset_control_buffers();
		} 
		// Otherwise, proceed as normal with game input
		else {
			if (game_state->game_input.dig_controls.switch_layer.was_pressed()) {
				switch_sandbox();
			}
			// Toggle step through or regular run
			else if (game_state->game_input.dig_controls.break_loop.was_pressed()) {
				if (game_state->loop_mode == Game_State_Type::fixed_time) {
					game_state->loop_mode = Game_State_Type::step;
				} else {
					game_state->loop_mode = Game_State_Type::fixed_time;
				}
			}
		}

		// Console is here as opposed to a specific layer because we always want it as part of the GUI
		if (game_state->gui_mode) {
			ImGui::SetNextWindowPos(ImVec2(10, 520), ImGuiCond_Once);
			game_state->console.Draw("dbconsole", &show_console);
		}

		if (!render_only) {
			active_sandbox.update(game_state->spt);
		}
		active_sandbox.render(game_state->spt);
		ImGui::Render();

		// If we didn't reset the controls because ImGui wanted them, do it now
		if (should_reset_controls) { 
			reset_control_buffers(); 
		}
	};
	
	//---Update and render if timing is appropriate
	// If we're running fixed time, update once we've accumulated enough time
	if (game_state->loop_mode == Game_State_Type::fixed_time) {
		if (saccum - saccum_last_update >= game_state->spt) {
			update_and_render(false);
		} else {
			return false;
		}
	}
	// If we're in break mode, only update if we hit step
	else {
		assert(game_state->loop_mode == Game_State_Type::step && "invalid loop mode");
		if (game_state->game_input.dig_controls.step_loop.was_pressed()) {
			update_and_render(false);
		} else {
			if (saccum - saccum_last_update >= game_state->spt) {
				update_and_render(true); //render only
			} else {
				return false;
			}
		}
	}
	
	return true;
}

//This function is called each time the game is hotloaded
//To initialize state local to its dll
init_game_hotloaded_proto(init_game_hotloaded) {
	ImGui::SetCurrentContext(&game_state->gui_context);
	game_state->gui_context.IO.RenderDrawListsFn = ImGuiRenderDrawLists;
	glDebugMessageCallbackARB(dbGLDebugMessageCallback, nullptr);

	//Switch as if we were in previous sandbox
	//Will normally just call our active sandboxe's switch_to
	//but if that is returning false now then we want to keep switching until it doesn't
	game_state->iactive_sandbox--;
	switch_sandbox();
}

extern "C" exchange_state_proto(exchange_state) {
	game_state = game_state_from_platform;
	static Game_Functions_Type game_functions;
	game_functions.init_game = &init_game;
	game_functions.init_game_hotloaded = &init_game_hotloaded;
	game_functions.run_game = &run_game;
	return &game_functions;
}
