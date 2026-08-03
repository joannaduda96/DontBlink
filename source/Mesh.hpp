struct Mesh {
	platform_file* file;
	const_str name; //Some meshes dont come from a file
	
	//Vertex and indexing data in RAM
	array<const float> verts;
	array<const float> tex_coords;
	array<const float> normals;
	array<const float> tangents;
	array<const float> bitangents;
	array<const uint32> indices;
	
	//Offset into GPU buffers where data is stored
	GLvoid* verts_offset;
	GLvoid* tex_coords_offset;
	GLvoid* normals_offset;
	GLvoid* tangents_offset;
	GLvoid* bitangents_offset;
	GLvoid* indices_offset;
	    
    float minima[3] = {100000.f, 100000.f, 100000.f};
    float maxima[3] = {-100000.f, -100000.f, -100000.f};

	//Calls glDrawElements for the given primitive
	//Binding requirements: Mesh
	void draw(GLenum mode);

#if 0
	//@todo (Harry) move this to asset table if you still need it
	//@rename (Harry) _ize it if you add it back in
	void printNodesRecursive(aiNode* curNode, fuint layer) {
		fox_for (_, layer) {
			gameLog.writeStr("---");
		}
		gameLog.writeStr(curNode->mName.C_Str());
		gameLog.writeStr("     ");
		aiVector3D scale;
		aiQuaternion quat;
		aiVector3D pos;
		curNode->mTransformation.Decompose(scale, quat, pos);
		gameLog.writeFloat(pos.x); gameLog.writeStr("  "); gameLog.writeFloat(pos.y); gameLog.writeStr("  "); gameLog.writeFloat(pos.z);
		gameLog.writeStr("\n");
		fox_for (i, curNode->mNumChildren) {
			printNodesRecursive(curNode->mChildren[i], layer + 1);
		}
	}
#endif
	
	void center_and_floor() {
		//Center around X and Y axis and place bottom on Y = 0
		auto& v = fox_interp_cast(array<float>, verts);
		for(int ivert = 0; ivert < v.len; ivert += 3) {
			fox_for(dim, 3) {
				if (v[ivert + dim] > maxima[dim]) {
					maxima[dim] = v[ivert + dim];
				} else if (v[ivert + dim] < minima[dim]) {
					minima[dim] = v[ivert + dim];
				}
			}
		}

		// Center around X axis
		for(int ivert = 0; ivert < v.len; ivert += 3) {
			v[ivert] += .5f * (minima[0] + maxima[0]);
		}
		// Move bottom of model to Y = 0
		for(int ivert = 1; ivert < v.len; ivert += 3) {
			v[ivert] -= minima[1];
		}
		// Center around Z axis
		for(int ivert = 2; ivert < v.len; ivert += 3) {
			v[ivert] += .5f * (minima[2] + maxima[2]);
		}
	}
};

void bind_mesh_buffers();

//---Hard programmed vertex data
//@todo figure out where this goes for hotloading
const float point_verts[] = {
	0.0f, 0.0f, 0.0f
};
const uint32 point_indices[] = {
	0
};

const float line_verts[] = {
	0.0f, 0.0f, 0.0f,
	1.0f, 1.0f, 1.0f,
};

const uint32 line_indices[] = {
	0, 1
};

const float axes_verts[] = {
	0.0f, 0.0f, 0.0f,
		
	1.0f, 0.0f, 0.0f,
	0.0f, 1.0f, 0.0f,
	0.0f, 0.0f, 1.0f,

	-1.0f, 0.0f, 0.0f,
	0.0f, -1.0f, 0.0f,
	0.0f, 0.0f, -1.0f
};
const uint32 axes_indices[] = {
	0, 1,
	0, 2,
	0, 3,
	0, 4,
	0, 5,
	0, 6
};
	
const float square_verts[] = {
	-1.0f, +1.0f, 0.0f, //Top left
	+1.0f, +1.0f, 0.0f, //Top right
	-1.0f, -1.0f, 0.0f, //Bottom left
	+1.0f, -1.0f, 0.0f  //Bottom right
};
const float square_tex_coords[] = {
	0.0f, 1.0f,
	1.0f, 1.0f,
	0.0f, 0.0f,
	1.0f, 0.0f
};
	
//0  1
//2  3
const uint32 square_indices[] = {
    0, 2, 1,
    3, 1, 2
};
