//Shared by the platform and game segment
//But not specific to any platform
constexpr fuint memory_size = gibibytes(1);

#define gl_function_ptr_decl(type, name) type name##_ptr

struct Game_State_Type {
	//---Input
	bool8 dig_was_down[dig_input_count];
	float analog_input[analog_input_count];
	Cursor cursor;
	Game_Input_Type game_input;
	
	//From the platform segment
	platform_update_file_type* platform_update_file;
	platform_error_exit_type* platform_error_exit;
	platform_read_file_type* platform_read_file;

	Console console;

	//---Loop related
	enum loop_mode_type {
		fixed_time,
		step,
	} loop_mode;
	float spt; //seconds per tick

	//---Sandbox system
	array<Sandbox*> all_sandboxes;
	Sandbox* all_sandboxes_b[5];
	fuint iactive_sandbox;

	Camera cam;

	//@todo redo this whole system
	Asset_Table_Type asset_table;
	const_str search_path; //system searches this path along with the directory the game is in @todo ifdef dev
	GLuint mesh_vertex_buffer;
	GLuint mesh_element_buffer;
	
	//Built in meshes
	//@todo figure out if we should even keep these
	//      with the new asset table
	Mesh* point_mesh;
	Mesh* line_mesh;
	Mesh* axes_mesh;
	Mesh* square_mesh;

	//@todo hotload these
	Mesh* cube_mesh;
	Mesh* ring_mesh;
	Mesh* sphere_mesh;
	Mesh* cylinder_mesh;

	Assimp::Importer imp;

	//---Textures
	//@todo hotload these
	//@todo same as with meshes
	Texture* brick;
	Texture* ohbaby;
	Texture* wood;
	
	//---Shaders
	//@todo same as with meshes
	fuint count_vert_attribs_enabled;
	Shader* currentlyBound = nullptr;

	//@todo hotload these
	Shader* bound_shader;
	Shader* shade_pos_color;
	Shader* shade_solid;
	Shader* shade_text;
	Shader* shade_light;
	Shader* shade_lamp;
	Shader* shade_circle;
	Shader* shade_textured;
	Shader* normal_visualizer;
	
	//---Sandboxes
	//@rename _sandbox
	Editor_Sandbox_Type editor;
	Physics_Sandbox_Type physics;
	Mk_Vis_Sandbox_Type mk_vis;
	AI_Sandbox_Type ai_sandbox;
	Empty_Sandbox_Type empty_sandbox;
	
	Json_Game_Data_Type json_game_data;
	
	//---Gui
	ImFontAtlas  gui_FontAtlas;
	ImGuiContext gui_context;
	bool         imgui_was_down[256];
	GLuint       gui_FontTexture;
	int          gui_ShaderHandle, gui_VertHandle, gui_FragHandle;
	int          gui_AttribLocationTex, gui_AttribLocationProjMtx;
	int          gui_AttribLocationPosition, gui_AttribLocationUV, gui_AttribLocationColor;
	unsigned int gui_VboHandle, gui_VaoHandle, gui_ElementsHandle;
	bool gui_mode = false;

	//---Log
	text_log log;
	stack_allocator heap_stack;

	//---OpenGL function pointers
	gl_function_ptr_decl(PFNGLCREATESHADERPROC,             glCreateShader);
	gl_function_ptr_decl(PFNGLCREATEPROGRAMPROC,            glCreateProgram);
	gl_function_ptr_decl(PFNGLSHADERSOURCEPROC,				glShaderSource);
	gl_function_ptr_decl(PFNGLCOMPILESHADERPROC,			glCompileShader);
	gl_function_ptr_decl(PFNGLGETSHADERIVPROC,				glGetShaderiv);
	gl_function_ptr_decl(PFNGLGETSHADERINFOLOGPROC,			glGetShaderInfoLog);
	gl_function_ptr_decl(PFNGLATTACHSHADERPROC,				glAttachShader);
	gl_function_ptr_decl(PFNGLLINKPROGRAMPROC,				glLinkProgram);
	gl_function_ptr_decl(PFNGLGETPROGRAMIVPROC,				glGetProgramiv);
	gl_function_ptr_decl(PFNGLGETPROGRAMINFOLOGPROC,		glGetProgramInfoLog);
	gl_function_ptr_decl(PFNGLDELETEPROGRAMPROC,			glDeleteProgram);
	gl_function_ptr_decl(PFNGLDETACHSHADERPROC,				glDetachShader);
	gl_function_ptr_decl(PFNGLDELETESHADERPROC,				glDeleteShader);
	gl_function_ptr_decl(PFNGLGENVERTEXARRAYSPROC,			glGenVertexArrays);
	gl_function_ptr_decl(PFNGLGETUNIFORMLOCATIONPROC,		glGetUniformLocation);
	gl_function_ptr_decl(PFNGLGETATTRIBLOCATIONPROC,		glGetAttribLocation);
	gl_function_ptr_decl(PFNGLENABLEVERTEXATTRIBARRAYPROC,	glEnableVertexAttribArray);
	gl_function_ptr_decl(PFNGLDISABLEVERTEXATTRIBARRAYPROC, glDisableVertexAttribArray);
	gl_function_ptr_decl(PFNGLVERTEXATTRIBPOINTERPROC,		glVertexAttribPointer);
	gl_function_ptr_decl(PFNGLDELETEVERTEXARRAYSPROC,		glDeleteVertexArrays);
	gl_function_ptr_decl(PFNGLUSEPROGRAMPROC,				glUseProgram);
	gl_function_ptr_decl(PFNGLBINDVERTEXARRAYPROC,			glBindVertexArray);
	gl_function_ptr_decl(PFNGLGENBUFFERSPROC,				glGenBuffers);
	gl_function_ptr_decl(PFNGLDELETEBUFFERSPROC,			glDeleteBuffers);
	gl_function_ptr_decl(PFNGLBUFFERDATAPROC,				glBufferData);
	gl_function_ptr_decl(PFNGLBUFFERSUBDATAPROC,			glBufferSubData);
	gl_function_ptr_decl(PFNGLBINDBUFFERPROC,				glBindBuffer);
	gl_function_ptr_decl(PFNGLBLENDEQUATIONPROC,			glBlendEquation);
	gl_function_ptr_decl(PFNGLACTIVETEXTUREPROC,			glActiveTexture);
	gl_function_ptr_decl(PFNGLBINDATTRIBLOCATIONPROC,       glBindAttribLocation);
	gl_function_ptr_decl(PFNGLTEXSTORAGE2DPROC,             glTexStorage2D);
	gl_function_ptr_decl(PFNGLTEXIMAGE3DPROC,               glTexImage3D);
	gl_function_ptr_decl(PFNGLUNIFORMMATRIX4FVPROC,         glUniformMatrix4fv);
	gl_function_ptr_decl(PFNGLUNIFORMMATRIX3FVPROC,			glUniformMatrix3fv);
	gl_function_ptr_decl(PFNGLUNIFORM2FVPROC,               glUniform2fv);
	gl_function_ptr_decl(PFNGLUNIFORM3FVPROC,               glUniform3fv);
	gl_function_ptr_decl(PFNGLUNIFORM4FVPROC,               glUniform4fv);
	gl_function_ptr_decl(PFNGLUNIFORM1UIPROC,               glUniform1ui);
	gl_function_ptr_decl(PFNGLUNIFORM1IPROC,                glUniform1i);
	gl_function_ptr_decl(PFNGLUNIFORM1FPROC,                glUniform1f);
	gl_function_ptr_decl(PFNGLDEBUGMESSAGECALLBACKARBPROC,  glDebugMessageCallbackARB);
	gl_function_ptr_decl(PFNGLDEBUGMESSAGECONTROLPROC,      glDebugMessageControl);
	gl_function_ptr_decl(PFNGLBINDSAMPLERPROC,              glBindSampler);
	gl_function_ptr_decl(PFNGLBLENDEQUATIONSEPARATEPROC,    glBlendEquationSeparate);
	gl_function_ptr_decl(PFNGLBLENDFUNCSEPARATEPROC,        glBlendFuncSeparate);
};
#undef gl_function_ptr_decl

#define init_game_proto(name) void name()
typedef init_game_proto(init_game_type);
#define init_game_hotloaded_proto(name) void name()
typedef init_game_hotloaded_proto(init_game_hotloaded_type);
#define run_game_proto(name) bool name(float saccum)
typedef run_game_proto(run_game_type);

struct Game_Functions_Type {
	init_game_type* init_game;
	init_game_hotloaded_type* init_game_hotloaded;
	run_game_type* run_game;
};

#define exchange_state_proto(name) Game_Functions_Type* name(Game_State_Type* game_state_from_platform)
typedef exchange_state_proto(exchange_state_type);

//---OpenGL function macros so we don't have to call OpenGL through game_state every single time
//   which there was a better way to do this
//   but my only other option is to prototype and define them in a different file
//   may be worth doing in the future
#define glCreateShader game_state->glCreateShader_ptr
#define glCreateProgram game_state->glCreateProgram_ptr
#define glShaderSource game_state->glShaderSource_ptr
#define glCompileShader game_state->glCompileShader_ptr
#define glGetShaderiv game_state->glGetShaderiv_ptr
#define glGetShaderInfoLog game_state->glGetShaderInfoLog_ptr
#define glAttachShader game_state->glAttachShader_ptr
#define glLinkProgram game_state->glLinkProgram_ptr
#define glGetProgramiv game_state->glGetProgramiv_ptr
#define glGetProgramInfoLog game_state->glGetProgramInfoLog_ptr
#define glDeleteProgram game_state->glDeleteProgram_ptr
#define glDetachShader game_state->glDetachShader_ptr
#define glDeleteShader game_state->glDeleteShader_ptr
#define glGenVertexArrays game_state->glGenVertexArrays_ptr
#define glGetUniformLocation game_state->glGetUniformLocation_ptr
#define glGetAttribLocation game_state->glGetAttribLocation_ptr
#define glEnableVertexAttribArray game_state->glEnableVertexAttribArray_ptr
#define glDisableVertexAttribArray game_state->glDisableVertexAttribArray_ptr
#define glVertexAttribPointer game_state->glVertexAttribPointer_ptr
#define glDeleteVertexArrays game_state->glDeleteVertexArrays_ptr
#define glUseProgram game_state->glUseProgram_ptr
#define glBindVertexArray game_state->glBindVertexArray_ptr
#define glGenBuffers game_state->glGenBuffers_ptr
#define glDeleteBuffers game_state->glDeleteBuffers_ptr
#define glBufferData game_state->glBufferData_ptr
#define glBufferSubData game_state->glBufferSubData_ptr
#define glBindBuffer game_state->glBindBuffer_ptr
#define glBlendEquation game_state->glBlendEquation_ptr
#define glActiveTexture game_state->glActiveTexture_ptr
#define glBindAttribLocation game_state->glBindAttribLocation_ptr
#define glTexStorage2D game_state->glTexStorage2D_ptr
#define glTexImage3D game_state->glTexImage3D_ptr
#define glUniformMatrix4fv game_state->glUniformMatrix4fv_ptr
#define glUniformMatrix3fv game_state->glUniformMatrix3fv_ptr
#define glUniform2fv game_state->glUniform2fv_ptr
#define glUniform3fv game_state->glUniform3fv_ptr
#define glUniform4fv game_state->glUniform4fv_ptr
#define glUniform1ui game_state->glUniform1ui_ptr
#define glUniform1i game_state->glUniform1i_ptr
#define glUniform1f game_state->glUniform1f_ptr
#define glDebugMessageCallbackARB game_state->glDebugMessageCallbackARB_ptr
#define glDebugMessageControl game_state->glDebugMessageControl_ptr
#define glBindSampler game_state->glBindSampler_ptr
#define glBlendEquationSeparate game_state->glBlendEquationSeparate_ptr
#define glBlendFuncSeparate game_state->glBlendFuncSeparate_ptr
