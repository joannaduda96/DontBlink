//@todo cleanups and @renames
void logOSError() {
	//@todo there is a windows function that will format this into a nice string FormatMessage or some such
	//@todo allow passing in an error code previously retrieved from GetLastError()
	game_state->log.write_str("GetLastError reports ");
	game_state->log.write_int(GetLastError(), true);
}

FILETIME get_file_last_write_time(const char* relative_path) {
	WIN32_FIND_DATA file_metadata;
	auto find_handle = FindFirstFileA(relative_path, &file_metadata);
	FILETIME last_write_time;
	zero(last_write_time);
	if (find_handle) {
		last_write_time = file_metadata.ftLastWriteTime;
		FindClose(find_handle);
	}
	return last_write_time;
}
	
bool get_file_data(platform_file& file, bool supress_not_found_logging) {
	auto handle = CreateFileA(file.path.b,
	                          GENERIC_READ,
	                          FILE_SHARE_READ,
	                          nullptr,
	                          OPEN_EXISTING,
	                          0,
	                          nullptr);
	if (handle != INVALID_HANDLE_VALUE) {
		auto file_size = GetFileSize(handle, nullptr);
		if (file_size != -1) {
			if (file_size) {
				auto ta = game_state->heap_stack.create_restore_point();
				file.data = platform_state.heap.alloc_array<uint8>(file_size);
				DWORD count_read_bytes;
				auto success = ReadFile(handle,
				                        (void*)file.data.b,
				                        (DWORD)file.data.len,
				                        &count_read_bytes,
				                        nullptr);
				//Shouldnt really ever fail here
				assert(success && count_read_bytes == file_size);
				CloseHandle(handle);
				return true;
			} else {
				CloseHandle(handle);
				zero(file.data);
				return true;
			}
		} else {
			game_state->log.write_str("Error getting size of file ");
		}
	} else {
		if (!supress_not_found_logging) {
			game_state->log.write_str("Error opening file ");
		}
	}
	if (!supress_not_found_logging) {
		game_state->log.write_str(file.path, true);
		logOSError();
	}
	CloseHandle(handle);
	return false;
}

bool platform_update_file(platform_file& file) {
	auto last_write_time = get_file_last_write_time(file.path.b);
	if (CompareFileTime(&last_write_time, &file.last_write_time) != 0) {
		auto old_data = file.data;
		if (get_file_data(file, false)) {
			platform_state.heap.free_array(old_data);
			file.last_write_time = last_write_time;
			return true;
		}
		//If we failed that means the file was deleted when we tried to refresh it
		//Just use the old one
		//The buffer won't have been touched
		//unless we failed in the middle of a read
	}
	return false;
}

platform_file* platform_read_file(const_str relative_path) {
#ifdef dblinkDev
	constexpr bool supress_initial_error_log = true;
#else
	constexpr bool supress_initial_error_log = false;
#endif

	auto rp = game_state->heap_stack.create_restore_point();
	auto& new_file = game_state->heap_stack.alloc<platform_file>();
	
	new_file.path = relative_path;
	if (get_file_data(new_file, supress_initial_error_log)) {
		new_file.last_write_time = get_file_last_write_time(new_file.path.b);
		return &new_file;
	}
	
#ifdef dblinkDev
	//Search alternative development folders
	const_str path_through_search_path[] = {
		game_state->search_path,
		relative_path
	};
	new_file.path = null_terminate(str_cat(path_through_search_path,
	                                      game_state->heap_stack),
	                              game_state->heap_stack);
	if (get_file_data(new_file, false)) {
		new_file.last_write_time = get_file_last_write_time(new_file.path.b);
		return &new_file;
	}
#endif

	game_state->heap_stack.restore(rp);
	return nullptr;
}

void platform_error_exit(const_str msg) {
	stack_str dyn_error_msg;
	use_as_array(game_state->heap_stack, dyn_error_msg);
	write_str(dyn_error_msg, msg);
	write_str(dyn_error_msg, " Check the log (DontBlink/log.txt) for more details.\n");
	write_char(dyn_error_msg, 0);
	MessageBoxA(nullptr,
	            &dyn_error_msg[0],
	            "Fatal Error",
	            MB_OK | MB_ICONERROR);
	ExitProcess(0);
}
