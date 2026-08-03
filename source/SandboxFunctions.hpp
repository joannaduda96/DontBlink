//Sandbox implementation
// Initialize each source so it has OpenAL bindings
void Sandbox::init() {
	switch (kind) {
	case sk_editor:
		((Editor_Sandbox_Type*)this)->init();
		return;
	case sk_physics:
		((Physics_Sandbox_Type*)this)->init();
		return;
	case sk_mk_vis:
		((Mk_Vis_Sandbox_Type*)this)->init();
		return;
	case sk_ai:
		((AI_Sandbox_Type*)this)->init();
		return;
	case sk_empty:
		((Empty_Sandbox_Type*)this)->init();
		return;
	}
	fox_unreachable("invalid sandbox kind");
}

void Sandbox::update(float dt) {
	switch (kind) {
	case sk_editor:
		((Editor_Sandbox_Type*)this)->update(dt);
		return;
	case sk_physics:
		((Physics_Sandbox_Type*)this)->update(dt);
		return;
	case sk_mk_vis:
		((Mk_Vis_Sandbox_Type*)this)->update(dt);
		return;
	case sk_ai:
		((AI_Sandbox_Type*)this)->update(dt);
		return;
	case sk_empty:
		((Empty_Sandbox_Type*)this)->update(dt);
		return;
	}
	fox_unreachable("invalid sandbox kind");
}

void Sandbox::render(float dt) {
	switch (kind) {
	case sk_editor:
		((Editor_Sandbox_Type*)this)->render(dt);
		return;
	case sk_physics:
		((Physics_Sandbox_Type*)this)->render(dt);
		return;
	case sk_mk_vis:
		((Mk_Vis_Sandbox_Type*)this)->render(dt);
		return;
	case sk_ai:
		((AI_Sandbox_Type*)this)->render(dt);
		return;
	case sk_empty:
		((Empty_Sandbox_Type*)this)->render(dt);
		return;
	}
	fox_unreachable("invalid sandbox kind");
}
	
bool Sandbox::switch_to() {
	switch (kind) {
	case sk_editor:
		return ((Editor_Sandbox_Type*)this)->switch_to();
	case sk_physics:
		return ((Physics_Sandbox_Type*)this)->switch_to();
	case sk_mk_vis:
		return ((Mk_Vis_Sandbox_Type*)this)->switch_to();
	case sk_ai:
		return ((AI_Sandbox_Type*)this)->switch_to();
	case sk_empty:
		return ((Empty_Sandbox_Type*)this)->switch_to();
	}
	fox_unreachable("invalid sandbox kind");
	return false;
}

void Sandbox::switch_from() {
	switch (kind) {
	case sk_editor:
		((Editor_Sandbox_Type*)this)->switch_from();
		return;
	case sk_physics:
		((Physics_Sandbox_Type*)this)->switch_from();
		return;
	case sk_mk_vis:
		((Mk_Vis_Sandbox_Type*)this)->switch_from();
		return;
	case sk_ai:
		((AI_Sandbox_Type*)this)->switch_from();
		return;
	case sk_empty:
		((Empty_Sandbox_Type*)this)->switch_from();
		return;
	}
}
	
bool Sandbox::exec_console_command(const char* cmd) {
	switch (kind) {
	case sk_editor:
		return ((Editor_Sandbox_Type*)this)->exec_console_command(cmd);
	case sk_physics:
		return ((Physics_Sandbox_Type*)this)->exec_console_command(cmd);
	case sk_mk_vis:
		return ((Mk_Vis_Sandbox_Type*)this)->exec_console_command(cmd);
	case sk_ai:
		return ((AI_Sandbox_Type*)this)->exec_console_command(cmd);
	case sk_empty:
		return ((Empty_Sandbox_Type*)this)->exec_console_command(cmd);
	}
	fox_unreachable("invalid sandbox kind");
	return false;
}

void Sandbox::initSoundSources() { 
	fox_for(indxSource, SOURCES_PER_LAYER) {
		sources[indxSource].init();
	}
}

Source* Sandbox::getFreeSource() {
	fox_for(indxSource, SOURCES_PER_LAYER) {
		if (sources[indxSource].free) {
			return &sources[indxSource];
		}
	}

	game_state->log.write_str("Non-fatal error: A layer tried to use more sources than it has allocated.");
	return nullptr;
}
  
// Streams next chunk of each active sound
void Sandbox::streamActiveSounds() {
	fox_for(indxSource, SOURCES_PER_LAYER) {
		Source *curSource = &sources[indxSource];
		if (!curSource->free) {
			// Stream next chunk of audio if we find a free buffer
			ALint numProcessed;
			alGetSourcei(curSource->al_source, AL_BUFFERS_PROCESSED, &numProcessed);
			fox_for(indxBuf, numProcessed) {
				ALuint backBuffer;
				alSourceUnqueueBuffers(curSource->al_source, 1, &backBuffer);
          
				auto count_bytes_read = fox_min(curSource->num_bytes_remaining, (fuint)DEFAULT_STREAM_CHUNK);
				if (count_bytes_read) {
					alBufferData(backBuffer,               
					             curSource->sound->format,              
					             curSource->pcm_buf_pos, 
					             count_bytes_read,
					             curSource->sound->frequency);

					curSource->num_bytes_remaining -= count_bytes_read;
					curSource->pcm_buf_pos += count_bytes_read / sizeof(int16); // raw bytes -> int16s
					alSourceQueueBuffers(curSource->al_source, 1, &backBuffer);
				}
			}
		}
	}
}

void Sandbox::clearFinishedSounds() {
	fox_for(indxSource, SOURCES_PER_LAYER) {
		Source* curSource = &sources[indxSource];
		ALint sourceState;
		alGetSourcei(curSource->al_source, AL_SOURCE_STATE, &sourceState);
		ALint numQueuedBuffers;
		alGetSourcei(curSource->al_source, AL_BUFFERS_QUEUED, &numQueuedBuffers);

		if (curSource->num_bytes_remaining == 0 
		    && sourceState == AL_STOPPED) {
			alSourceUnqueueBuffers(curSource->al_source, numQueuedBuffers, curSource->buffers);
			curSource->sound = nullptr;
			curSource->pcm_buf_pos = nullptr;
			curSource->num_bytes_remaining = 0;
			curSource->free = true;
		}
	}
}

Source* Sandbox::playSound(Sound* sound) {
	Source* source = getFreeSource();
	if (source != nullptr) {
		// Point the source to the sound
		source->sound = sound;
		source->pcm_buf_pos = sound->pcm_data.b;
		source->num_bytes_remaining = sound->pcm_data.len;
		source->free = false;
      
		// Load buffers with initial data
		fox_for(indxBuf, BUFFERS_PER_SOURCE) {
			auto count_bytes_read = fox_min(source->num_bytes_remaining, DEFAULT_STREAM_CHUNK);
			alBufferData(source->buffers[indxBuf],  // buffer handle
			             source->sound->format,     // format
			             source->pcm_buf_pos,         // pointer to data
			             count_bytes_read,            // num bytes
			             source->sound->frequency); // sample freq
			source->num_bytes_remaining -= count_bytes_read;
			source->pcm_buf_pos += count_bytes_read / sizeof(int16); // raw bytes -> int16s
		}

		// Add freshly filled buffers to queue, tell OpenAL to start streaming
		alSourceQueueBuffers(source->al_source, BUFFERS_PER_SOURCE, source->buffers);
		alSourcePlay(source->al_source);
	}
    
	return source;
}
