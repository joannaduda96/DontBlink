//Drawing function implementation
void draw_point(glm::vec3 wpos, glm::vec3 color) {
	ST point_transform = ST::no_transform();
	point_transform.translate = wpos;
	game_state->shade_solid->set_uniform(Shader::uhi_M, point_transform);
	game_state->shade_solid->set_view_transform_uniform();
	game_state->shade_solid->set_uniform(Shader::uhi_color, color);
	game_state->point_mesh->draw(GL_POINTS);
}

void draw_vec(glm::vec3 basis, glm::vec3 worigin, glm::vec3 color) {
	//draw_line with p0 = worigin, v = p1 - worigin; p1 = v + worigin
	ST line_transform;
	line_transform.scale = basis;
	line_transform.translate = worigin;
	game_state->shade_solid->set_uniform(Shader::uhi_M, line_transform);
	game_state->shade_solid->set_view_transform_uniform();
	game_state->shade_solid->set_uniform(Shader::uhi_color, color);
	game_state->line_mesh->draw(GL_LINES);
}

void draw_line(glm::vec3 wp0, glm::vec3 wp1, glm::vec3 color) {
	draw_vec(wp1 - wp0, wp0, color);
}

void draw_axes(float uniform_scale) {
	//@todo(thomas): Make the axes draw as unique colors instead of
	//@todo(Joey) but this is pretty :(
	auto scale_mat = glm::scale(glm::vec3(uniform_scale));
	game_state->shade_pos_color->bind();
	game_state->shade_pos_color->set_uniform(Shader::uhi_M, scale_mat);
	game_state->shade_pos_color->set_view_transform_uniform();
	game_state->axes_mesh->draw(GL_LINES);
}
void draw_square(glm::vec3 wpos, glm::quat rot, glm::vec2 wsize, glm::vec3 color) {
	SRT square_transform;
	square_transform.scale = glm::vec3(wsize[0], wsize[1], 1.0f);
	square_transform.rot = rot;
	square_transform.translate = wpos;
	game_state->shade_solid->set_uniform(Shader::uhi_M, square_transform);
	game_state->shade_solid->set_view_transform_uniform();
	game_state->shade_solid->set_uniform(Shader::uhi_color, color);
	game_state->square_mesh->draw(GL_TRIANGLES);
}

void draw_aab(ST transform, glm::vec3 color) {
	game_state->shade_solid->set_uniform(Shader::uhi_M, mat4_from_st(transform));
	game_state->shade_solid->set_view_transform_uniform();
	game_state->shade_solid->set_uniform(Shader::uhi_color, color);
	game_state->cube_mesh->draw(GL_TRIANGLES);
}

void draw_box(SRT transform, glm::vec3 color) {
	game_state->shade_solid->set_uniform(Shader::uhi_M, transform);
	game_state->shade_solid->set_view_transform_uniform();
	game_state->shade_solid->set_uniform(Shader::uhi_color, color);
	game_state->cube_mesh->draw(GL_TRIANGLES);
}

void draw_box_textured(SRT transform, int texture, linked_array<Light> lights) {
	game_state->shade_textured->set_uniform(Shader::uhi_M, transform);
	game_state->shade_textured->set_view_transform_uniform();
    game_state->shade_textured->set_uniform(2, glm::mat3(glm::transpose(glm::inverse(mat4_from_srt(transform)))));
	switch (texture) {
	case 0:
		game_state->brick->bind();
		break;
	case 1:
		game_state->ohbaby->bind();
		break;
	case 2: 
		game_state->wood->bind();
		break;
	}
	game_state->shade_textured->set_uniform_sampler(Shader::uhi_sampler + 1, 0);
	//lights
	int curUnif = 4;
	fox_for (iLight, lights.len()) {
		auto& cur = lights[iLight];
		if (cur.active) {
			game_state->shade_textured->set_uniform(curUnif, cur.pos);
			game_state->shade_textured->set_uniform(curUnif+1, glm::vec4(cur.color,cur.intensity));
			game_state->shade_textured->set_uniform_uint(curUnif+2, 1);
		}
		else {
			game_state->shade_textured->set_uniform(curUnif, glm::vec3(0));
			game_state->shade_textured->set_uniform(curUnif + 1, glm::vec4(0));
			game_state->shade_textured->set_uniform_uint(curUnif + 2, 0);
		}
		curUnif += 3;
	}
	game_state->cube_mesh->draw(GL_TRIANGLES);
}

void draw_box_normals(SRT transform, glm::vec3 color) {
    game_state->normal_visualizer->set_uniform(Shader::uhi_M, transform);
	game_state->normal_visualizer->set_view_transform_uniform();
	game_state->normal_visualizer->set_uniform(2, glm::mat3x3(glm::transpose(glm::inverse(mat4_from_srt(transform)))));
	game_state->normal_visualizer->set_uniform(3, color);
	game_state->cube_mesh->draw(GL_TRIANGLES);
}

void draw_mesh_normals(SRT transform, glm::vec3 color, Mesh* mesh) {
	game_state->normal_visualizer->set_uniform(Shader::uhi_M, transform);
	game_state->normal_visualizer->set_view_transform_uniform();
	game_state->normal_visualizer->set_uniform(2, glm::mat3x3(glm::transpose(glm::inverse(mat4_from_srt(transform)))));
	game_state->normal_visualizer->set_uniform(3, color);
	mesh->draw(GL_TRIANGLES);
}

void draw_mesh(SRT transform, glm::vec3 color, Mesh* mesh) {
	game_state->shade_solid->bind();
	game_state->shade_solid->set_uniform(Shader::uhi_M, transform);
	game_state->shade_solid->set_view_transform_uniform();
	game_state->shade_solid->set_uniform(2, color);
	mesh->draw(GL_TRIANGLES);
}

void draw_wireframe_box(SRT transform, glm::vec3 color) {
	game_state->shade_solid->bind();
	game_state->shade_solid->set_uniform(Shader::uhi_M, transform);
	game_state->shade_solid->set_view_transform_uniform();
	game_state->shade_solid->set_uniform(2, color);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	game_state->cube_mesh->draw(GL_TRIANGLES);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

void draw_ring(SRT transform, glm::vec3 color) {
	game_state->shade_solid->set_uniform(Shader::uhi_M, transform);
	game_state->shade_solid->set_view_transform_uniform();
	game_state->shade_solid->set_uniform(2, color);
	game_state->ring_mesh->draw(GL_TRIANGLES);
}

//Binding requirements: shade_circle, mesh
//@todo make circle mesh, see mesh
void draw_circle(SRT circle_transform, glm::vec3 color, fuint count_verts) {
	game_state->shade_circle->set_uniform(Shader::uhi_M, circle_transform);
	game_state->shade_circle->set_view_transform_uniform();
	game_state->shade_circle->set_uniform(Shader::uhi_color, color);
	game_state->shade_circle->set_uniform_uint(Shader::uhi_circle_vert_count, count_verts);
	//our geometry shader ignores input
	//so we could draw anything to produce the circle
	game_state->point_mesh->draw(GL_POINTS);
	game_state->shade_circle->set_uniform(Shader::uhi_M, circle_transform);
	game_state->shade_circle->set_view_transform_uniform();
	game_state->shade_circle->set_uniform(Shader::uhi_color, color);
	game_state->shade_circle->set_uniform_uint(Shader::uhi_circle_vert_count, count_verts);
	//our geometry shader ignores input
	//so we could draw anything to produce the circle
	game_state->point_mesh->draw(GL_POINTS);
}
