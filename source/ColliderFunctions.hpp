//Collider function implementations
//@todo see Collider.hpp we should remove the draw functions
//then @todo remove this file
void Collider_Box::draw(const glm::vec3& override_color) const {
	auto transform = get_srt();
	draw_box(transform, override_color);
}

void Collider_Cylinder::draw(const glm::vec3& color) const {
	game_state->shade_solid->set_uniform(Shader::uhi_color, color);
		
	SRT cyl_transform;
	cyl_transform.scale = glm::vec3(radius, half_height * 2.0f, radius);
	cyl_transform.rot = rotation_from_vectors(std_axis(1), axis);
	cyl_transform.translate = pos;
	game_state->shade_solid->set_view_transform_uniform();
	game_state->shade_solid->set_uniform(Shader::uhi_M, cyl_transform);
	game_state->cylinder_mesh->draw(GL_TRIANGLES);
}
