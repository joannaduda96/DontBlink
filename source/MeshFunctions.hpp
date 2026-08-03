//@todo add an additional mask that doesn't bind unneeded attributes.
void Mesh::draw(GLenum mode) {
	assert(game_state->count_vert_attribs_enabled
	       && game_state->count_vert_attribs_enabled <= 5);
	glVertexAttribPointer(Shader::vah_pos, //attribute
	                      3,               //size
	                      GL_FLOAT,        //type
	                      GL_FALSE,        //normalized?
	                      0,               //stride
	                      verts_offset);    //array buffer offset
	
	if (game_state->count_vert_attribs_enabled > 1) {
		assert(tex_coords.len);
		glVertexAttribPointer(Shader::vah_tex_coord,
		                      2,
		                      GL_FLOAT,
		                      GL_FALSE,
		                      0,
		                      tex_coords_offset);
		if (game_state->count_vert_attribs_enabled > 2) {
			assert(normals.len);
			glVertexAttribPointer(Shader::vah_normal,
			                      3,
			                      GL_FLOAT,
			                      GL_FALSE,
			                      0,
			                      normals_offset);
			if (game_state->count_vert_attribs_enabled > 3) {
				assert(tangents.len);
				glVertexAttribPointer(Shader::vah_tangent,
				                      3,
				                      GL_FLOAT,
				                      GL_FALSE,
				                      0,
				                      tangents_offset);
				if (game_state->count_vert_attribs_enabled > 4) {
					assert(bitangents.len);
					glVertexAttribPointer(Shader::vah_bitangent,
					                      3,
					                      GL_FLOAT,
					                      GL_FALSE,
					                      0,
					                      bitangents_offset);
				}
			}
		}
	}
	
	glDrawElements(mode,
	               (GLsizei)indices.len,
	               GL_UNSIGNED_INT,
	               indices_offset);
}

void bind_mesh_buffers() {
	glBindBuffer(GL_ARRAY_BUFFER, game_state->mesh_vertex_buffer);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, game_state->mesh_element_buffer);
}
