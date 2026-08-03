//Game data as JSON structures
struct Json_Game_Data_Type {
    json editor;
    json mesh_addrs;
    json tex_addrs;
};

//Third party conversions
json glm_vec3_to_json(glm::vec3 vec) {
	json vec_json;
	vec_json["x"] = vec.x;
	vec_json["y"] = vec.y;
	vec_json["z"] = vec.z;
	return vec_json;
}
glm::vec3 glm_vec3_from_json(json& vec_json) {
	glm::vec3 vec;
	vec.x = vec_json["x"];
	vec.y = vec_json["y"];
	vec.z = vec_json["z"];
	return vec;
}

json glm_mat3_to_json(glm::mat3 mat) {
	json mat_json;
	mat_json["00"] = mat[0][0];
	mat_json["01"] = mat[0][1];
	mat_json["02"] = mat[0][2];
	mat_json["10"] = mat[1][0];
	mat_json["11"] = mat[1][1];
	mat_json["12"] = mat[1][2];
	mat_json["20"] = mat[2][0];
	mat_json["21"] = mat[2][1];
	mat_json["22"] = mat[2][2];
	return mat_json;
}
glm::mat3 glm_mat3_from_json(const json& mat_json) {
	glm::mat4 mat;
	mat[0][0] = mat_json["00"];
	mat[0][1] = mat_json["01"];
	mat[0][2] = mat_json["02"];
	mat[1][0] = mat_json["10"];
	mat[1][1] = mat_json["11"];
	mat[1][2] = mat_json["12"];
	mat[2][0] = mat_json["20"];
	mat[2][1] = mat_json["21"];
	mat[2][2] = mat_json["22"];
	return mat;
}

void save_json_to_disk(json& global_entry, const char* out_file) {
	std::ofstream stream(out_file);
	stream << std::setw(4) << global_entry << std::endl;
}
