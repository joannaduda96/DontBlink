//Implementation of Shader.hpp
void Shader::init() {
	//Read shader files
	GLint compile_result;
	GLint info_log_len;
	GLenum shader_tys[] = {
		GL_VERTEX_SHADER,
		GL_GEOMETRY_SHADER,
		GL_FRAGMENT_SHADER
	};
	handle = glCreateProgram();

	fox_for (ishader, 3) {
		if (info.names[ishader].len) {
			auto& shader_contents = files[ishader]->data;
			if (shader_contents.len) {
				//Create the shaders
				GLuint shader_id = glCreateShader(shader_tys[ishader]);
					
				glShaderSource(shader_id, 1, (GLchar**)&shader_contents.b, (GLint*)&shader_contents.len);
				glCompileShader(shader_id);

				//Check compilation
				glGetShaderiv(shader_id, GL_COMPILE_STATUS, &compile_result);
				glGetShaderiv(shader_id, GL_INFO_LOG_LENGTH, &info_log_len);
				if (compile_result) {
					glAttachShader(handle, shader_id);
					continue;
				} else {
					auto error_log = game_state->heap_stack.alloc_str(info_log_len + 1);
					glGetShaderInfoLog(shader_id, info_log_len, nullptr, error_log.b);
					error_log.len -= 2; //Avoids printing null terminators
					game_state->log.write_str("Error compiling shader ");
					game_state->log.write_str(info.names[ishader]);
					game_state->log.write_str(":\n");
					game_state->log.write_str(error_log);
					game_state->log.write_str("\n\n");
				}
			} else {
				game_state->log.write_str("Error, shader ");
				game_state->log.write_str(info.names[ishader]);
				game_state->log.write_str(" is empty!");
			}
			init_to_fallback();
			return;
		}
	}
	glLinkProgram(handle);
	
	//Check program compilation
	glGetProgramiv(handle, GL_LINK_STATUS, &compile_result);
	glGetProgramiv(handle, GL_INFO_LOG_LENGTH, &info_log_len);
	if (!compile_result) {
		auto error_log = game_state->heap_stack.alloc_str(info_log_len + 1);
		glGetProgramInfoLog(handle, info_log_len, nullptr, error_log.b);
		error_log.len -= 2; //Avoid printing null terminators
		game_state->log.write_str("Error linking shader:\n");
		game_state->log.write_str(error_log);
		game_state->log.write_str("\n\n");
		init_to_fallback();
		return;
	}
	
	uniform_handles = game_state->heap_stack.alloc_array<GLuint>(info.uniform_names.len);
	fox_for (iuniform, info.uniform_names.len) {
		auto handleUniform = glGetUniformLocation(handle,
		                                          info.uniform_names[iuniform].b);
		if (handleUniform == -1) {
			game_state->log.write_str("Warning: shader uniform ");
			game_state->log.write_str(info.uniform_names[iuniform]);
			game_state->log.write_str(" not found in ");
			game_state->log.write_str(info.names[0]);
			if (info.names[1].len) {
				game_state->log.write_str(" or ");
				game_state->log.write_str(info.names[1]);
			}
			game_state->log.write_str(" or ");
			game_state->log.write_str(info.names[2], true);
		}
		uniform_handles[iuniform] = handleUniform;
	}
	is_fallback = false;
}

//@todo make a fallback shader
void Shader::init_to_fallback() {
	handle = game_state->shade_solid->handle;
	uniform_handles = game_state->shade_solid->uniform_handles;
	is_fallback = true;
}

void Shader::destroy() {
	if (!is_fallback) {
#ifdef _DEBUG
		//@todo we should either print a warning if we unbind a shader with destroy
		//      or have this in release as well
		if (is_bound) {
			glUseProgram(0);
			game_state->bound_shader = nullptr;
			is_bound = false;
		}
#endif
		glDeleteProgram(handle);
		//@leak @todo delete uniform_handles or make it a maxed inline array or something
	}
}

void Shader::bind() {
	//@todo cleanup and @rename
#ifdef _DEBUG
	if (game_state->bound_shader) {
		game_state->bound_shader->is_bound = false;
	}
	is_bound = true;
	game_state->bound_shader = this;
#endif
	
	glUseProgram(handle);
	
	//Enable/disable vertex attributes
	//This is really gross, why do you make me do this OpenGL
	fint count_vert_attribs_to_change_enabled = (fint)game_state->count_vert_attribs_enabled - (fint)info.vert_attrib_count;
	if (count_vert_attribs_to_change_enabled) {
		if (count_vert_attribs_to_change_enabled > 0) {
			//Disable some attributes
			for (fuint attrib = game_state->count_vert_attribs_enabled - 1;
			     attrib >= info.vert_attrib_count;
			     attrib--) {
				glDisableVertexAttribArray((GLuint)attrib);
			}
		} else {
			//Enable some attributes
			for (fuint attrib = game_state->count_vert_attribs_enabled;
			     attrib < info.vert_attrib_count;
			     attrib++) {
				glEnableVertexAttribArray((GLuint)attrib);
			}
		}
	}
	game_state->count_vert_attribs_enabled = info.vert_attrib_count;
}
	
//Set uniforms, binding requirements: the shader
void Shader::set_uniform(fuint indx, const glm::vec3& newVal) const {
	assert(is_bound);
	glUniform3fv(uniform_handles[indx], 1, &newVal[0]);
}
void Shader::set_uniform(fuint indx, const glm::vec4& newVal) const {
	assert(is_bound);
	glUniform4fv(uniform_handles[indx], 1, &newVal[0]);
}
void Shader::set_uniform(fuint indx, const glm::mat3& newVal) const {
	assert(is_bound);
	glUniformMatrix3fv(uniform_handles[indx], 1, GL_FALSE, &newVal[0][0]);
}
void Shader::set_uniform(fuint indx, const glm::mat4& newVal) const {
	assert(is_bound);
	glUniformMatrix4fv(uniform_handles[indx], 1, GL_FALSE, &newVal[0][0]);
}
void Shader::set_view_transform_uniform() {
	set_uniform(Shader::uhi_VP, game_state->cam.screen_from_world());
}
void Shader::set_uniform(fuint indx, const SRT& transform) const {
	set_uniform(indx, mat4_from_srt(transform));
}
void Shader::set_uniform(fuint indx, const ST& transform) const {
	set_uniform(indx, mat4_from_st(transform));
}
void Shader::set_uniform_sampler(fuint indx, GLint activeTexture) const {
	assert(is_bound);
	glUniform1i(uniform_handles[indx], activeTexture); 
}
void Shader::set_uniform_float(fuint indx, float newVal) const {
	assert(is_bound);
	glUniform1f(uniform_handles[indx], (GLfloat)newVal);
}
void Shader::set_uniform_uint(fuint indx, GLuint newVal) const {
	assert(is_bound);
	glUniform1ui(uniform_handles[indx], newVal);
}
