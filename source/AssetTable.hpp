//Handles loading and retrieving assets
//@todo removal, lifetime, streaming, etc.
//@todo not currently freeing file memory...ever
//@todo better error handling
//@future would be incredibly nice
//        to automatically download assets if they are missing or broken

//@todo move the const_str name to be in the asset itself
struct Asset_Table_Type {
	linked_array<Mesh> meshes;
	linked_array<Texture> textures;
	linked_array<Sound> sounds;
	linked_array<Shader> shaders;

	void init();
	Mesh& get_mesh(const_str name);
    Mesh& add_mesh_from_arrays(const_str name,
                               array<const float> verts,
                               array<const float> texCoords,
                               array<const uint32> indices);
	Texture& get_texture(const_str name);
	Sound& get_sound(const_str name);
	Shader& get_shader(Shader_Info info);
	void refresh_shader(Shader_Info& info);
	
	void send_gpu_meshes();
	void send_gpu_textures();
};
