struct Light {
	bool active;
	glm::vec3 pos;
	glm::vec3 color;
	float intensity;
};

static Light create_light(glm::vec3 pos1, glm::vec3 color1, float intensity1) {
	Light l;
	l.pos = pos1;
	l.color = color1;
	l.intensity = intensity1;
	if (intensity1 < .05f) {
		l.active = false;
	} else {
		l.active = true;
	}
	return l;
}

struct Directional_Light {
	bool active;
	glm::vec3 dir;
	glm::vec3 color;
	float intensity;
};

static Directional_Light create_directional_light(glm::vec3 dir1, glm::vec3 color1, float intensity1) {
	Directional_Light l;
	l.dir = dir1;
	l.color = color1;
	l.intensity = intensity1;
	if (intensity1 < .05f) l.active = false;
	else l.active = true;
	return l;
}
