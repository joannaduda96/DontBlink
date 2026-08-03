json Component_Visible::to_json() {
	json ent_json;
	ent_json["m"] = (uint64)m;
	ent_json["transform"] = transform.to_json();
	ent_json["roughMap"] = (uint64)roughMap;
	ent_json["aoMap"] = (uint64)aoMap;
	return ent_json;
}

void Component_Visible::init_from_json(json& ent_as_json) {
	is_removed = false;
	transform.from_json(ent_as_json["transform"]);

	//@todo spader make serialization work with the new asset table, should really just be storing the mesh name
	// Restore mesh pointers
	int64 mesh = ent_as_json["m"];
	std::string meshAddr = std::to_string(mesh);
	std::string meshName = game_state->json_game_data.mesh_addrs[meshAddr];
	m = &game_state->asset_table.get_mesh( { meshName.c_str(), meshName.size() } );

#if 0
	//@todo spader
	//@rename spader
	//Restore tex pointers
	constStr texNames[] = { "albedo", "normalMap", "roughMap", "aoMap" };
	fox_for(itex, 4) {
		int64 tex_ptr = ent_as_json[texNames[itex].b];
		std::string addr_str = std::to_string(tex_ptr);
		std::string texName = game_state->json_game_data.tex_addrs[addr_str];
		textures[itex] = &assetTable.get_texture(texName.c_str());
	}
#endif
}

//Binding requirements: mesh, shade_light
void Component_Visible::draw(GLenum mode) {
	fox_for (itexture, 4) {
		glActiveTexture(GL_TEXTURE0 + itexture);
		textures[itexture]->bind();
	}
	game_state->shade_light->set_view_transform_uniform();
	game_state->shade_light->set_uniform(Shader::uhi_M, transform);
	m->draw(mode);
}
