//Structures for representing linear transformatoins
struct SRT {
	glm::vec3 scale;
	glm::quat rot;
	glm::vec3 translate;

	static SRT no_transform() {
		SRT t;
		t.scale = glm::vec3(1.0f);
		t.rot = glm::quat();
		t.translate = glm::vec3(0.0f);
		return t;
	}

    json to_json() {
        json transform_json;
        transform_json["scale.x"] = scale.x;
        transform_json["scale.y"] = scale.y;
        transform_json["scale.z"] = scale.z;
        transform_json["rot.x"] = rot.x;
        transform_json["rot.y"] = rot.y;
        transform_json["rot.z"] = rot.z;
        transform_json["rot.w"] = rot.w;
        transform_json["translate.x"] = translate.x;
        transform_json["translate.y"] = translate.y;
        transform_json["translate.z"] = translate.z;
        return transform_json;
    }

    void from_json(json& loaded_transform) {
        scale.x = loaded_transform["scale.x"];
        scale.y = loaded_transform["scale.y"];
        scale.z = loaded_transform["scale.z"];
        rot.x = loaded_transform["rot.x"];
        rot.y = loaded_transform["rot.y"];
        rot.z = loaded_transform["rot.z"];
        rot.w = loaded_transform["rot.w"];
        translate.x = loaded_transform["translate.x"];
        translate.y = loaded_transform["translate.y"];
        translate.z = loaded_transform["translate.z"];
    }
};


struct ST {
	glm::vec3 scale;
	glm::vec3 translate;

	static ST no_transform() {
		ST t;
		t.scale = glm::vec3(1.0f);
		t.translate = glm::vec3(0.0f);
		return t;
	}
};

struct ST2D {
	glm::vec2 scale;
	glm::vec2 translate;

	static ST2D no_transform() {
		ST2D t;
		t.scale = glm::vec2(1.0f);
		t.translate = glm::vec2(0.0f);
		return t;
	}
};

//Bounds for collision detection
struct RectBounds {
	glm::vec2 bounds[2];

	bool isPointIn(glm::vec2 p) {
		fox_for (dim, 2) {
			if (bounds[0][dim] > p[dim]
			 || p[dim] > bounds[1][dim]) {
				return false;
			}
		}
		return true;
	}
};

//Matrix conversion functions
glm::mat4 mat4_from_srt(const SRT& t) {
	glm::mat4 scaleMat, rotMat, translateMat;
	fox_for (dim, 3) {
		scaleMat[dim][dim] = t.scale[dim];
		translateMat[3][dim] = t.translate[dim];
	}
	rotMat = mat4_cast(t.rot);
	return translateMat * rotMat * scaleMat;
}

glm::mat4 mat4_from_st(const ST& t) {
	glm::mat4 stMat;
	fox_for (dim, 3) {
		stMat[dim][dim] = t.scale[dim];
		stMat[3][dim] = t.translate[dim];
	}
	return stMat;
}
