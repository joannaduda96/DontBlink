//Drawing functions for basic geometry

//Binding requirements: shadeSolid, mesh
void draw_point(glm::vec3 wpos, glm::vec3 color);
void draw_vec(glm::vec3 basis, glm::vec3 worigin, glm::vec3 color);
void draw_line(glm::vec3 wp0, glm::vec3 wp1, glm::vec3 color);
void draw_axes(float uniform_scale);
void draw_square(glm::vec3 wpos, glm::quat rot, glm::vec2 wsize, glm::vec3 color); //@todo make this a transform?
void draw_aab(ST transform, glm::vec3 color);
void draw_box(SRT transform, glm::vec3 color);
void draw_box_textured(SRT transform, int texture, linked_array<Light> lights);
void draw_wireframe_box(SRT transform, glm::vec3 color);
void draw_ring(SRT transform, glm::vec3 color);

//Binding requirements: shadeCircle, mesh
//@todo make circle mesh, see mesh
void draw_circle(SRT circle_transform, glm::vec3 color, fuint count_verts);
void draw_box_normals(SRT transform, glm::vec3 color);
