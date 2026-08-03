//---OV callbacks for lib vorbisfile
//This structure and the below functions mimick FILE, fread, fseek, and ftell respectively
struct DB_OV_File_Buffer {
	array<uint8> buffer;
	fuint point;
};

//read (size*countBytes) into out_buffer, advance buffer position
//return count bytes read
//vorbis always uses one for size
size_t db_ov_read_buffer(void* out_buffer,
                         size_t unused,
                         size_t count_requested_bytes,
                         void* file_buffer) {
	(void)unused;
	auto& in_buffer = *(DB_OV_File_Buffer*)file_buffer;
	auto count_bytes_read = fox_min(count_requested_bytes, (in_buffer.buffer.len - 1) - in_buffer.point);
	if (count_bytes_read > 0) {
		memcpy(out_buffer, (void*)&in_buffer.buffer[in_buffer.point], count_bytes_read);
		in_buffer.point += count_bytes_read;
	}
	return count_bytes_read;
}

int32 db_ov_seek_buffer(void* file_buffer, ogg_int64_t offset, int32 whence) {
	auto& in_buffer = *(DB_OV_File_Buffer*)file_buffer;  
	switch (whence) {
	case SEEK_SET:
		in_buffer.point = offset;
		break;
	case SEEK_CUR:
		in_buffer.point += offset;
		break;
	case SEEK_END:
		in_buffer.point = (fuint)((fint)(in_buffer.buffer.len - 1) + offset);
		break;
	default:
		fox_unreachable("invalid whence code");
	}
	return 0;
}

long db_ov_get_buffer_pos(void* file_buffer) {
	auto& in_buffer = *(DB_OV_File_Buffer*)file_buffer;
	return (fint)in_buffer.point;
}

struct Sound {
	ALenum format;
	ALsizei frequency;
	array<int16> pcm_data;
	
	platform_file* file;
	const_str name;
};

struct Source {
	ALuint al_source;
	ALuint buffers[BUFFERS_PER_SOURCE]; // front buffer and back buffer
	Sound* sound;
	int16* pcm_buf_pos;
	fuint num_bytes_remaining;
	bool free;

	// Init functions (generates OpenAL internals needed to play sound)
	void init() {
		alGenBuffers(BUFFERS_PER_SOURCE, buffers);
		alGenSources(1, &al_source);
		alSourcef(al_source, AL_GAIN, 1.0f);
		alSourcef(al_source, AL_PITCH, 2.0f);
		alSourcei(al_source, AL_LOOPING, AL_FALSE);
		free = true;
	}
};
