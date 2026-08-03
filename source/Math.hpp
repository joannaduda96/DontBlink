//General math helper functions and constants to accompany glm
const float pi = 3.14159265359f;
const float half_pi = 0.5f * 3.14159265359f;
const float two_pi = 2.0f * 3.14159265359f;

//@todo these don't really belong in math
const glm::vec3 blue_color(0.0f, 0.0f, 1.0f);
const glm::vec3 red_color(1.0f, 0.0f, 0.0f);
const glm::vec3 green_color(0.0f, 1.0f, 0.0f);
const glm::vec3 black_color(0.0f, 0.0f, 0.0f);
const glm::vec3 white_color(1.0f, 1.0f, 1.0f);
const glm::vec3 gray_color(0.25f, 0.25f, 0.25f);
const glm::vec3 purple_color(0.55f, 0.0f, 1.0f);
const glm::vec3 pink_color(0.8f, 0.0f, 0.9f);
const glm::vec3 more_appealing_green_color(0.f, .5f, 0.2f);
const glm::vec3 eigengrau_color(22.0f / 255.0f, //The color seen in the abscence of light
                                22.0f / 255.0f,
                                29.0f / 255.0f);
const glm::vec3 orange_color(1.0f,
                             124.0f / 255.0f,
                             30.0f / 255.0f);

bool is_almost(float x, float y, float within_this_value) {
	return glm::abs(x - y) <= within_this_value;
}

bool is_almost(glm::vec3 v0, glm::vec3 v1, float within_this_value) {
	fox_for (dim, 3) {
		if (!is_almost(v0[dim], v1[dim], within_this_value)) {
			return false;
		}
	}
	return true;
}

template<typename vtype>
vtype limit_to_axis(const vtype& v, const vtype& dir) {
	return dir * glm::dot(v, dir);
}

template<typename vtype>
vtype midpoint(const vtype& v0, const vtype& v1) {
	return (v0 + v1) * 0.5f;
}

float vec3_max_elem(const glm::vec3& v) {
	return fox_max(fox_max(v[0], v[1]), v[2]);
}

float vec3_min_elem(const glm::vec3& v) {
	return fox_min(fox_min(v[0], v[1]), v[2]);
}

//Lenght squared
template<typename vtype>
float len_sq(vtype v) {
	return glm::dot(v, v);
}

//v0 x (v1 x v2)
glm::vec3 triple_cross(const glm::vec3& v0,
                       const glm::vec3& v1,
                       const glm::vec3& v2) {
	return (v1 * glm::dot(v0, v2)) - (v2 * glm::dot(v0, v1));
}

//Make v orthogonal to normal but otherwise in the same direction
glm::vec3 make_orthogonal(glm::vec3 v, glm::vec3 normal) {
	return triple_cross(normal, v, normal);
}

//Normalize or return zero if zero vector
template<typename vtype>
vtype norm_or_zero(vtype vec) {
	auto len = glm::length(vec);
	if (len > 0.000005f) {
		return vec / len;
	} else {
		return glm::vec3();
	}
}

//Convert a 2D transform to a 3D one
glm::mat4 mat4_from_2d_mat3(glm::mat3 m3) {
	glm::mat4 m4;
	fox_for (i, 2) {
		fox_for (j, 2) {
			m4[i][j] = m3[i][j];
		}
	}
	fox_for (dim, 2) {
		m4[3][dim] = m3[2][dim];
	}
	return m4;
}

//Convert a mat3 representing a rotation to a mat4 representing the same
glm::mat4 rot_mat4_from_mat3(glm::mat3 m3) {
	glm::mat4 m4;
	fox_for (i, 3) {
		fox_for (j, 3) {
			m4[i][j] = m3[i][j];
		}
	}
	return m4;
}

glm::vec3 std_axis(fuint iaxis) {
	glm::vec3 r;
	r[iaxis] = 1.0f;
	return r;
}

//Get the indices of the axes that aren't the excluded one
void iother_two_std_axes(fuint* out_others, fuint iexcluded_axis) {
	fox_for (ia, 2) {
		out_others[ia] = (iexcluded_axis + ia + 1) % 3;
	}
}

//Generate a matrix for a rotation that makes std_axis(newZAxis) the Z axis
//NOTE: some of these axes will necessarily be negative because we don't want reflection
glm::mat3 rot_world_from_std_axis_as_z(fuint newZAxis) {
	glm::mat3 r;
	switch (newZAxis) {
	case 0: //Rotate 90 degrees about Y
		r[0] = std_axis(2);
		r[1] = std_axis(1);
		r[2] = -std_axis(0);
		return r;
	case 1: //Rotate -90 degrees about X
		r[0] = std_axis(0);
		r[1] = std_axis(2);
		r[2] = -std_axis(1);
		return r;
	case 2: //Do nothing
		return r; //Identity
	}
	fox_unreachable("invalid rotation axis");
	return glm::mat3();
}

//Get a rotation that transforms unrotated into rotated
glm::mat4 mat_rot_from_vectors(glm::vec3 unrotated, glm::vec3 rotated) {
	//Create a rotation that will get us from true up to camera up
	auto axis = glm::cross(unrotated, rotated);
	
	//Cross product scales vector by sin of angle between vectors
	//So we can extract that info from the vector
	auto angle = asin(glm::length(axis));
	glm::mat4 rot;
	if (!is_almost(angle, 0.0f, 0.0000005f)) {
		rot = glm::rotate(angle, glm::normalize(axis));
	}
	
	return rot;
}

glm::quat rotation_from_vectors(glm::vec3 unrotated, glm::vec3 rotated) {
	//Create a rotation that will get us from true up to camera up
	auto axis = glm::cross(unrotated, rotated);
	
	//Cross product scales vector by sin of angle between vectors
	//So we can extract that info from the vector
	auto angle = asin(glm::length(axis));
	if (!is_almost(angle, 0.0f, 0.0000005f)) {
		return glm::angleAxis(angle, glm::normalize(axis));
	}
	return glm::quat();
}

glm::mat3 basis_from_norm_as_z(glm::vec3 norm) {
	return mat_rot_from_vectors(std_axis(2), norm);
}

/* Rotation matrices are B * P * H
     Heading: rotation about y-axis
     Pitch: rotation about x-axis
     Bank: rotation about z-axis

   @NOTE(thomas): I dislike having two of everything, but I am also not sure
   how to properly limit and canonicalize angles if we don't know their form.
   I also kind of like the idea of deg/rad being type checked
@todo i don't like this
@todo IMO just minimize the conversions
@todo ie we should only be converting when dealing directly with the user
*/
struct Angles_Deg {
	union {
		glm::vec3 data;
		struct {
			float x;
			float y;
			float z;
		};
		struct {
			float pitch;
			float heading;
			float bank;
		};
	};

    Angles_Deg() {
        data = glm::vec3();
    }
	float operator[](fuint i) {
        return data[i];
    }

	// Limits an angle to (-180, 180]
	void limit_angle(int indx_angle) {
		float angle = data[indx_angle];
		while (angle <= -180.f) {
			angle += 360.f;
		}
		while (angle > 180.f) {
			angle -= 360.f;
		}
		data[indx_angle] = angle;
	}

	/* Make the Euler angles unique
	   Rules for canonical set:
	   -90 <= pitch <= 90
	   -180 < heading <= 180
	   -180 < bank <= 180
	   if pitch == +/- 90, then bank == 0 (For Gimbal lock)
	*/
	void canonize() {
		//Limit pitch to +-90 degrees
		limit_angle(0);
		while (pitch < -90.f) {
			pitch += 90.f;
			heading += 180.f;
			bank += 180.f;
		}
		while (pitch > 90.f) {
			pitch -= 90.f;
			heading += 180.f;
			bank += 180.f;
		}
		limit_angle(1);
		limit_angle(2);
	}

	glm::mat3 to_mat3() {
		glm::mat3 bank_mat = glm::rotate(glm::radians(bank), std_axis(2));
		glm::mat3 pitch_mat = glm::rotate(glm::radians(pitch), std_axis(0));
		glm::mat3 heading_mat = glm::rotate(glm::radians(heading), std_axis(1));
		return bank_mat * pitch_mat * heading_mat;
	}

};

struct Angles_Rad {
	union {
		glm::vec3 data;
		struct {
			float x;
			float y;
			float z;
		};
		struct {
			float pitch;
			float heading;
			float bank;
		};
	};

    Angles_Rad() {
        data = glm::vec3();
    }
	float operator[](fuint i) {
        return data[i];
    }

	// Limits an angle to (-180, 180]
	void limit_angle(int indx_angle) {
		float angle = data[indx_angle];
		while (angle <= -pi) {
			angle += two_pi;
		}
		while (angle > pi) {
			angle -= two_pi;
		}
		data[indx_angle] = angle;
	}

	/* Make the Euler angles unique
	   Rules for canonical set:
	   -90 <= pitch <= 90
	   -180 < heading <= 180
	   -180 < bank <= 180
	   if pitch == +/- 90, then bank == 0 (For Gimbal lock)
	*/
	void canonize() {
		//Limit pitch to +-90 degrees
		limit_angle(0);
		while (pitch < -half_pi) {
			pitch += half_pi;
			heading += pi;
			bank += pi;
		}
		while (pitch > half_pi) {
			pitch -= half_pi;
			heading += pi;
			bank += pi;
		}
		limit_angle(1);
		limit_angle(2);
	}

	glm::mat3 to_mat3() {
		glm::mat3 bank_mat = glm::rotate(bank, std_axis(2));
		glm::mat3 pitch_mat = glm::rotate(pitch, std_axis(0));
		glm::mat3 heading_mat = glm::rotate(heading, std_axis(1));
		return bank_mat * pitch_mat * heading_mat;
	}

};

//Derived by multiplying standard basis rotation matrices and solving for angles
//Multiplying by -1.f to fix handedness
//@NOTE(thomas) ask Joey for clarification about above
//@todo this should not be in degrees at all
//@todo its really ugly because of all the conversions
Angles_Deg canonical_angles_from_mat3(const glm::mat3 rot) {
	Angles_Deg out_ang;
	out_ang.pitch = -1.f * glm::degrees(asin(-1.f * rot[1][2]));

	// When cos(pitch) = 0, we have to tweak to avoid Gimbal lock
	if (is_almost(cos(glm::radians(out_ang.pitch)), 0.f, .0001f)) {
		out_ang.bank = 0.f;
		out_ang.heading = -1.f * glm::degrees(atan2(-1.f * rot[2][0], rot[0][0]));
	} else {
		out_ang.bank = -1.f * glm::degrees(atan2(rot[1][0], rot[1][1]));
		out_ang.heading = -1.f * glm::degrees(atan2(rot[0][2], rot[2][2]));
	}
	
	out_ang.canonize();
	return out_ang;
}

glm::quat quatFromAngles(Angles_Deg& ang) {
	//TODO: convert directly
	return glm::toQuat(ang.to_mat3());
}
glm::quat quatFromAngles(Angles_Rad& ang) {
	//@todo convert directly
	return glm::toQuat(ang.to_mat3());
}

struct Polynomial_3 {
	glm::vec4 coefficients;

	float eval_at(float point) {
		return coefficients[3] * glm::pow(point, 3) +
			   coefficients[2] * glm::pow(point, 2) +
			   coefficients[1] * point +
			   coefficients[0];
	}

	float eval_at_clamp(float point, float min, float max) {
		float result = eval_at(point);
		return fox_max(fox_min(result, max), min);
	}

};

// amp * sin(period * k - phase_shift)
struct Sine_Func {
	float amp = 1.f;
	float period = 1.f;
	float phase_shift = 1.f;

	float eval_at(float point) {
		return amp * glm::sin(period * point - phase_shift);		
	}
};

#if 0
// @STL(thomas)
// Perlin Noise Generation
// Reference: http://eastfarthing.com/blog/2015-04-21-noise/

// The basic idea is to break up the XY plane into a grid, attach a pseudorandom
// gradient to each point on the grid, and determine the noise from a specific
// coordinate by running it through a nice spline and then dotting it with the
// gradient of each of the four grid points closest to it.
int perlin_perms[256];
glm::vec2 perlin_gradients[256];

// This just generates a pseudorandom permutation of numbers
// in [0, 255], and some pseudorandom 2D vectors to go with them
void generate_perlin_constants() {
	fox_for(indx, 256) {
        int other = rand() % (indx + 1); 
        if (indx > other) {
            perlin_gradients[indx] = perlin_gradients[other];
		}
        perlin_gradients[other] = perlin_gradients[indx];
        perlin_gradients[indx] = glm::vec2(cosf(two_pi * indx / 256), sinf(two_pi * indx / 256));
    }
}
#endif

// 3x^2 - 2x^3
float smooth_step(float point) {
    point = glm::abs(point);
	if (point >= 1.0f) {
		return 0.0f;
	} else {
		return (3.0f - 2.0f * point) * point * point;
	}
}

// Returns the noise given at point when only considering the influence
// of a single gradient vector. These get summed up to find the total noise.
float surflet(glm::vec2& point, glm::vec2& grad) {
    return smooth_step(point.x) * smooth_step(point.y) * glm::dot(point, grad);
}

#if 0
float gen_perlin_noise(float x, float y) {
    int floor_x = floorf(x);
    int floor_y = floorf(y);
	int mask = 255;
	
    float result = 0.0f;
	fox_for(offset, 2) {
		int grid_y = floor_y + offset;
		fox_for(ix, 2) {
			int grid_x = floor_x + offset;
			int hash = perlin_perms[(perlin_perms[grid_x & mask] + grid_y) & mask];
			result += surflet(glm::vec2(x - grid_x, y - grid_y), perlin_gradients[hash]);
		}
	}
		
    return result;
}
#endif

//---Geometric primitive tests
glm::vec3 closest_point_on_line_seg_to_point(glm::vec3 line_seg_v0, glm::vec3 line_seg_v1, glm::vec3 point) {
	//Find closest point on line to origin
	glm::vec3 line_seg = line_seg_v1 - line_seg_v0;
	//Project origin onto line_seg, get parameteric distance on line seg
	auto proj_dist_on_line_seg = glm::dot(point - line_seg_v0, line_seg) / len_sq(line_seg);
	proj_dist_on_line_seg = glm::clamp(proj_dist_on_line_seg, 0.0f, 1.0f);
	return line_seg_v0 + proj_dist_on_line_seg * line_seg;
}
	
