//Asset table implementation
void Asset_Table_Type::init() {
	meshes.link_capacity = 128;
	textures.link_capacity = 128;
	sounds.link_capacity = 128;
	shaders.link_capacity = 128;

	meshes.mem_src = &game_state->heap_stack;
	textures.mem_src = &game_state->heap_stack;
	sounds.mem_src = &game_state->heap_stack;
	shaders.mem_src = &game_state->heap_stack;

	meshes.init();
	textures.init();
	sounds.init();
	shaders.init();
}

template<typename Asset_Type>
bool imatching_name(linked_array<Asset_Type> asset_array,
                    const_str name,
                    fuint& out_i) {
	auto matches_name = [&](const Asset_Type& asset) {
		return asset.name == name;
	};
	return asset_array.first(matches_name, out_i);
}

template<typename Asset_Type>
Asset_Type& add_asset(linked_array<Asset_Type>& asset_array,
                      const_str name) {
	auto& new_asset = asset_array.push_zero();
	new_asset.name = name;
	new_asset.file = game_state->platform_read_file(new_asset.name);
	if (!new_asset.file) {
		game_state->log.write_str("Asset not found ");
		game_state->log.write_str(name);
		game_state->platform_error_exit("Missing asset!"); //@todo print asset name
		//@todo handle these with fallback assets
	}
	return new_asset;
}	

Mesh& Asset_Table_Type::get_mesh(const_str name) {
	fuint imesh;
	if (imatching_name(meshes, name, imesh)) {
		return meshes[imesh];
	}
	
	auto& new_mesh = add_asset(meshes, name);
	auto& file_data = new_mesh.file->data;
	//see http://assimp.sourceforge.net/lib_html/postprocess_8h.html
	//for enum definitions and other enums we could use
	auto scene = game_state->imp.ReadFileFromMemory(file_data.b, file_data.len,
	                                    //@todo (Harry) should these all be here?
	                                    aiProcess_Triangulate
	                                    | aiProcess_JoinIdenticalVertices
	                                    | aiProcess_ImproveCacheLocality
										| aiProcess_FlipWindingOrder,
	                                    "fbx");
	if (!scene) {
		game_state->log.write_str("Assimp Importing Error reading file ");
		game_state->log.write_str(name);
		game_state->log.write_str(":\n\t");
		game_state->log.write_str(game_state->imp.GetErrorString());
		game_state->platform_error_exit("Broken asset!"); 
	}

	//@todo take advantage of contiguity of certain aiMesh members
	auto* assimpMesh = scene->mMeshes[0];
	//printNodesRecursive(scene->mRootNode, 0);

	stack_array<float> dyn_verts;
	use_as_array(game_state->heap_stack, dyn_verts);
	//used to convert from blender which has the z axis as up to the game which has y as up
	int axisOrder[3] = { 0,2,1 };
	//Load vertices
	fox_for(indxVert, assimpMesh->mNumVertices) {
		fox_for (dim, 3) {
			dyn_verts.push(assimpMesh->mVertices[indxVert][axisOrder[dim]]);
		}
	}

	//Load Texture coordinates
	stack_array<float> dyn_tex_coords;
	use_as_array(game_state->heap_stack, dyn_tex_coords);
	if (assimpMesh->mTextureCoords[0]) {
		fox_for (indxVert, assimpMesh->mNumVertices) { //countVerts == countTexCoords
			fox_for (dim, 2) {
				dyn_tex_coords.push(assimpMesh->mTextureCoords[0][indxVert][dim]);
			}
		}
	}

	//Load normals
	stack_array<float> dyn_normals;
	use_as_array(game_state->heap_stack, dyn_normals);
	if (assimpMesh->HasNormals()) {
		fox_for(indxNormal, assimpMesh->mNumVertices) { //countVerts == countNormals
			fox_for (dim, 3) {
				dyn_normals.push(assimpMesh->mNormals[indxNormal][axisOrder[dim]]);
			}
		}
	}

	//Load tangents
	stack_array<float> dyn_tangents;
	use_as_array(game_state->heap_stack, dyn_tangents);
	if (assimpMesh->HasTangentsAndBitangents()) {
		fox_for(indxTangent, assimpMesh->mNumVertices) { //countVerts == countTangents
			fox_for(dim, 3) {
				dyn_tangents.push(assimpMesh->mTangents[indxTangent][axisOrder[dim]]);
			}
		}
	}

	//Load bitangents
	stack_array<float> dyn_bitangents;
	use_as_array(game_state->heap_stack, dyn_bitangents);
	if (assimpMesh->HasTangentsAndBitangents()) {
		fox_for(indxBitangent, assimpMesh->mNumVertices) { //countVerts == countBitangents
			fox_for(dim, 3) {
				dyn_bitangents.push(assimpMesh->mBitangents[indxBitangent][axisOrder[dim]]);
			}
		}
	}

	//Load indices
	stack_array<uint32> dyn_indices;
	use_as_array(game_state->heap_stack, dyn_indices);
	fox_for(indxFace, assimpMesh->mNumFaces) {
		fox_for (dim, 3) {
			dyn_indices.push(assimpMesh->mFaces[indxFace].mIndices[axisOrder[dim]]);
		}
	}

	//Put our stackarrays into regular arrays
	new_mesh.verts = const_array_from_var_array(dyn_verts.elems);
	new_mesh.tex_coords = const_array_from_var_array(dyn_tex_coords.elems);
	new_mesh.normals = const_array_from_var_array(dyn_normals.elems);
	new_mesh.tangents = const_array_from_var_array(dyn_tangents.elems);
	new_mesh.bitangents = const_array_from_var_array(dyn_bitangents.elems);
	new_mesh.indices = const_array_from_var_array(dyn_indices.elems);
	return new_mesh;
}

Mesh& Asset_Table_Type::add_mesh_from_arrays(const_str name,
                                             array<const float> verts,
                                             array<const float> tex_coords,
                                             array<const uint32> indices) {
	auto& new_mesh = meshes.push_zero();
	new_mesh.name = name;
    new_mesh = {};
	new_mesh.verts = verts;
	new_mesh.tex_coords = tex_coords;
	new_mesh.indices = indices;
	return new_mesh;
}

Texture& Asset_Table_Type::get_texture(const_str name) {
	fuint itexture;
	if (imatching_name(textures, name, itexture)) {
		return textures[itexture];
	}

	auto& new_texture = add_asset(textures, name);
	auto& file_data = new_texture.file->data;
	//We automatically handle errors within stbi by setting an error handling callback
	stbi_set_flip_vertically_on_load(true); //@todo move this elsewhere so it only gets called once
	new_texture.pixel_data = stbi_load_from_memory(file_data.b,
	                                              (int32)file_data.len,
	                                              (int32*)&new_texture.px_size[0],
	                                              (int32*)&new_texture.px_size[1],
	                                              (int32*)&new_texture.channel_count,
	                                              0);

	if (!new_texture.pixel_data) {
		game_state->log.write_str("Error loading texture ");
		game_state->log.write_str(name);
		game_state->log.write_str(" stbi reports: ");
		game_state->log.write_str(stbi__g_failure_reason, true);
		game_state->platform_error_exit("Broken texture!");
	}

	return new_texture;
}

Sound& Asset_Table_Type::get_sound(const_str name) {
	fuint isound;
	if (imatching_name(sounds, name, isound)) {
		return sounds[isound];
	}
	
	auto& new_sound = add_asset(sounds, name);
	auto& file_data = new_sound.file->data;
	DB_OV_File_Buffer ov_file_buffer;
	ov_file_buffer.buffer = file_data;
	ov_file_buffer.point = 0;
    
	ov_callbacks callbacks;
	callbacks.read_func = &db_ov_read_buffer;
	callbacks.seek_func = &db_ov_seek_buffer;
	callbacks.tell_func = &db_ov_get_buffer_pos;
	callbacks.close_func = nullptr; //Don't automatically close

	OggVorbis_File audio_file;
	//NOTE: 0 0 indicates that we haven't started reading the file yet
	auto open_err_code = ov_open_callbacks(&ov_file_buffer, &audio_file, 0, 0, callbacks);
	if (!open_err_code) {
		auto vorbisInfo = ov_info(&audio_file, -1);
		bool stereo = (vorbisInfo->channels > 1);
		if (stereo) {
			new_sound.format = AL_FORMAT_MONO16;
		} else {
			new_sound.format = AL_FORMAT_STEREO16;
		}

		new_sound.frequency = vorbisInfo->rate;
      
		stack_array<int16> audio_data;
		use_as_array(game_state->heap_stack, audio_data);
		int16* bufPos = nullptr;
		fuint remaining_buf_space = 0;
		int bitstream;
		while (true) {
			if (!remaining_buf_space) {
				//Read audio file in 256 byte chunks 
				// (note(thomas): reading in larger chunks caused Errors 
				bufPos = &audio_data.elems.b[audio_data.len()];
				audio_data.expand(128); // 128 16-bit ints is 256 bytes
				remaining_buf_space = 256;
			}

			auto count_bytes_read = ov_read(&audio_file,
			                              (char*)bufPos,
			                              (int)remaining_buf_space,
			                              0,           //little endian
			                              2,           //16 bit
			                              1,           //Signed
			                              &bitstream); //Output bitstream
			if (count_bytes_read == 0) {
				break; //Read whole file successfully
			}
			if (count_bytes_read < 0) {
				//Negative bytesRead means an error message
				const_str err_msg;
				switch (count_bytes_read) {
				case OV_HOLE:
					err_msg = "OV_HOLE: indicates there was an interruption in the data.\n";
					break;
				case OV_EBADLINK:
					err_msg = "OV_EBADLINK: indicates that an invalid stream "
						"section was supplied to libvorbisfile, "
						"or the requested link is corrupt.\n";
					break;
				case OV_EINVAL:
					err_msg = "OV_EINVAL: indicates the initial file headers "
						"couldn't be read or are corrupt, "
						"or that the initial open call for vf failed.\n";
					break;
				default:
					fox_unreachable("invalid ov error code");
				}
				game_state->log.write_str("Error reading OGG Vorbis file ");
				game_state->log.write_str(name);
				game_state->log.write_str(":\n");
				game_state->log.write_str(err_msg);
				game_state->platform_error_exit("Broken sound!");
			}

			remaining_buf_space -= count_bytes_read;
		}

		//Cleanup ogg vorbis memory
		ov_clear(&audio_file);
		new_sound.pcm_data = audio_data.elems;
	} else {
		//Failed to open ogg vorbis file
		const_str err_msg;
		switch (open_err_code) {
		case OV_EREAD:
			err_msg = "OV_EREAD: A read from media returned an error.\n";
			break;
		case OV_ENOTVORBIS:
			err_msg = "OV_ENOTVORBIS: Bitstream does not contain any Vorbis data.\n";
			break;
		case OV_EVERSION:
			err_msg = "OV_EVERSION: Vorbis version mismatch.\n";
			break;
		case OV_EBADHEADER:
			err_msg = "OV_EBADHEADER: Invalid Vorbis bitstream header.\n";
			break;
		case OV_EFAULT:
			err_msg = "OV_EFAULT: Internal logic fault; indicates a bug or heap/stack corruption.\n";
			break;
		default:
			fox_unreachable("invalid OV error code");
		}
		game_state->log.write_str("Error opening OGG Vorbis file ");
		game_state->log.write_str(name);
		game_state->log.write_str(":\n");
		game_state->log.write_str(err_msg);
		game_state->platform_error_exit("Broken sound!");
	}
	return new_sound;
}

Shader& Asset_Table_Type::get_shader(Shader_Info info) {
	fuint ishader;	
	auto all_names_match = [&](const Shader& asset) {
		fox_for (iname, 3) {
			if (asset.info.names[iname] != info.names[iname]) {
				return false;
			}
		}
		return true;
	};
	if (shaders.first(all_names_match, ishader)) {
		return shaders[ishader];
	}

	auto& new_shader = shaders.push_zero();
	new_shader.info = info;
	bool failed = false;
	fox_for (ishader_file, 3) {
		if (info.names[ishader_file].len) {
			new_shader.files[ishader_file] = game_state->platform_read_file(info.names[ishader_file]);
			if (!new_shader.files[ishader_file]) {
				failed = true;
				break;
			}
		}
	}
	if (failed) {
		new_shader.init_to_fallback();
	} else {
		new_shader.init();
	}
	return new_shader;
}

void Asset_Table_Type::refresh_shader(Shader_Info& info) {
	fox_for (ishader, shaders.len()) {
		if (shaders[ishader].info.names[0] == info.names[0]
			&& shaders[ishader].info.names[1] == info.names[1]
			&& shaders[ishader].info.names[2] == info.names[2]) {
			//Same shader but some of the info could have changed
			auto info_changed = shaders[ishader].info != info;
			bool file_changed = false;
			bool failed = false;
			fox_for (ishader_file, 3) {
				if (shaders[ishader].files[ishader_file]) {
					auto*& shader_file = shaders[ishader].files[ishader_file];
					if (shader_file) {
						file_changed = game_state->platform_update_file(*shaders[ishader].files[ishader_file])
							        || file_changed;
					} else {
						shader_file = game_state->platform_read_file(info.names[ishader_file]);
						if (!shader_file) {
							failed = true;
							break;
						}
					}
				}
			}
			if (failed) {
				shaders[ishader].destroy();
				shaders[ishader].init_to_fallback();
			} else if (info_changed || file_changed) {
				shaders[ishader].destroy();
				shaders[ishader].info = info;
				shaders[ishader].init();
			}
		}
	}
}

//Binding requirements: mesh
void Asset_Table_Type::send_gpu_meshes() {
	stack_array<float> vert_attributes;
	auto rp = use_as_array(game_state->heap_stack, vert_attributes);

	fox_for (imesh, meshes.len()) {
		auto& cur_mesh = meshes[imesh];
		cur_mesh.verts_offset = (GLvoid*)vert_attributes.size();
		vert_attributes.push_array(cur_mesh.verts);

		cur_mesh.tex_coords_offset = (GLvoid*)vert_attributes.size();
		vert_attributes.push_array(cur_mesh.tex_coords);

		cur_mesh.normals_offset = (GLvoid*)vert_attributes.size();
		vert_attributes.push_array(cur_mesh.normals);

		cur_mesh.tangents_offset = (GLvoid*)vert_attributes.size();
		vert_attributes.push_array(cur_mesh.tangents);

		cur_mesh.bitangents_offset = (GLvoid*)vert_attributes.size();
		vert_attributes.push_array(cur_mesh.bitangents);
	}
		
	stack_array<uint32> indices;
	use_as_array(game_state->heap_stack, indices);

	fox_for (imesh, meshes.len()) {
		auto& cur_mesh = meshes[imesh];
		cur_mesh.indices_offset = (GLvoid*)indices.size();
		indices.push_array(cur_mesh.indices);
	}
		
	glBufferData(GL_ARRAY_BUFFER,
	             vert_attributes.size(),
	             &vert_attributes[0],
	             GL_STATIC_DRAW);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER,
	             indices.size(),
	             &indices[0],
	             GL_STATIC_DRAW);
	game_state->heap_stack.restore(rp);
}

void Asset_Table_Type::send_gpu_textures() {
	array<GLuint> texture_handles = game_state->heap_stack.alloc_array<uint32>(textures.len());
	glGenTextures((GLsizei)textures.len(), &texture_handles[0]);

	fox_for (itexture, textures.len()) {
		auto& cur_texture = textures[itexture];
		GLenum format;
		switch (cur_texture.channel_count) {
		case 1:
			format = GL_RED;
			break;
		case 3:
			format = GL_RGB;
			break;
		case 4: 
			format = GL_RGBA;
			break;
		default:
			fox_unreachable("Invalid format should've been caught when loading file.\n");
			format = 0;
		}

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, cur_texture.handle = texture_handles[itexture]);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexImage2D(GL_TEXTURE_2D,
		             0,
		             GL_RGBA,
		             (GLsizei)cur_texture.px_size[0],
		             (GLsizei)cur_texture.px_size[1],
		             0,
		             format,
		             GL_UNSIGNED_BYTE,
		             (GLvoid*)cur_texture.pixel_data);
	}
}
