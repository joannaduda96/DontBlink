//The portion of the platform segment which is visible to the game segment
//@todo change file io with the asset table changes
#define load_gl_proc(type, name) if(!(name=(type)wglGetProcAddress(#name))) { game_state->platform_error_exit("Coulnd't load OpenGL!"); } //@todo logging and better error handling

struct platform_file {
	//Guaranteed to be null termianted
	//@rename nt_path
	const_str path;
	FILETIME last_write_time;
	array<uint8> data;
};

#define platform_update_file_proto(name) bool name(platform_file& file);
typedef platform_update_file_proto(platform_update_file_type);
#define platform_read_file_proto(name) platform_file* name(const_str relative_path);
typedef platform_read_file_proto(platform_read_file_type);
#define platform_error_exit_proto(name) void name(const_str msg);
typedef platform_error_exit_proto(platform_error_exit_type);
