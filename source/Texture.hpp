struct Texture {
	uint8* pixel_data;
	uint32 px_size[2];
	uint32 channel_count;
	
	GLuint handle;

	platform_file* file;
	const_str name;
	
	//Be sure to have the desired texture unit active
	void bind() {
		glBindTexture(GL_TEXTURE_2D, handle);
	}
};
