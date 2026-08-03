//OpenGL shaders which preread the location of all uniforms
//Some uniform locations are fixed for convenience
//i.e. that uniformName will appear on a fixed index in the array if it appears at all
struct Shader_Info {
	const_str names[3]; // One for each kind of shader compiled in (vs, fs, etc)
	array<const_str> uniform_names;
	uint8 vert_attrib_count;
};

bool operator==(Shader_Info& i0, Shader_Info& i1) {
	return i0.names[0] == i1.names[0]
		&& i0.names[1] == i1.names[1]
		&& i0.names[2] == i1.names[2]
		&& i0.uniform_names == i1.uniform_names
		&& i0.vert_attrib_count == i1.vert_attrib_count;
}

bool operator!=(Shader_Info& i0, Shader_Info& i1) {
	return !(i0 == i1);
}

struct Shader {
	Shader_Info info;
	const_str names[3];
	platform_file* files[3];
	bool is_fallback;

	enum Uniform_Handle_Index_Type {
		uhi_M = 0,
		uhi_VP = 1,
		uhi_color = 2,
		uhi_sampler = 2,
		uhi_circle_vert_count = 2,
	};

	enum Vert_Attribute_Handle_Type {
		vah_pos = 0,
		vah_tex_coord = 1,
		vah_normal = 2,
		vah_tangent = 3,
		vah_bitangent = 4
	};

	//@rename _
	array<GLuint> uniform_handles;
	GLuint handle;

#ifdef _DEBUG
	bool is_bound;
#endif

	void bind();

	void init();
	void init_to_fallback();
	void destroy();
	
	//Set uniforms, binding requirements: the shader
	void set_uniform(fuint indx, const glm::vec3& newVal) const;
	void set_uniform(fuint indx, const glm::vec4& newVal) const;
	void set_uniform(fuint indx, const glm::mat3& newVal) const;
	void set_uniform(fuint indx, const glm::mat4& newVal) const;
	void set_view_transform_uniform();
	void set_uniform(fuint indx, const SRT& transform) const;
	void set_uniform(fuint indx, const ST& transform) const;
	void set_uniform_sampler(fuint indx, GLint activeTexture) const;
	void set_uniform_float(fuint indx, float newVal) const;
	void set_uniform_uint(fuint indx, GLuint newVal) const;
};
