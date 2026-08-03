//Windows entrypoint and platform layer for the game
struct Game_State_Type;
Game_State_Type* game_state;
#include "SharedIncludes.hpp"

struct Window {
	HWND handle;
	uint32 px_size[2];
	uint32 screen_center[2]; //Center of window in screen coordinates, i.e. NOT px_size / 2

	//Cursor
	RECT screen_cursor_lock_region; //Region in screen coordinates the cursor is locked to
	glm::vec2 rad_per_mmu;          //Radians per mouse move unit on each axis
                                    //(ie sensitivity, negative if inverted)
	HCURSOR default_cursor;         //Windows cursor handle
	bool in_focus;
};

//---Platform state
struct Platform_State_Type {
	//Memory
	virtual_allocator heap;

	//Game DLL
	HMODULE game_dll_handle;
	const_str dll_path;
	const_str copy_dll_path;
	FILETIME game_dll_last_write_time;

	//Windows windows
	stack_array<RECT> monitor_rects;
	fuint iprimary_monitor;
	Window game_window;

	//Input
	XINPUT_GAMEPAD* gamepad;
} platform_state;

internal void* gui_alloc_wrapper(size_t mem_size) {
	return platform_state.heap.alloc_block(mem_size).b;
}

internal void gui_free_wrapper(void* memory) {
	//@bug error invalid address on hotloading sometimes
	array<uint8> block;
	zero(block);
	block.b = (uint8*)memory;
	platform_state.heap.free_block(block); //Size is ignored
}

#include "WinInput.hpp"
#include "WinSharedFunctions.hpp"

//---OpenGL procedures specific to windows
PFNWGLCHOOSEPIXELFORMATARBPROC    wglChoosePixelFormatARB;
PFNWGLCREATECONTEXTATTRIBSARBPROC wglCreateContextAttribsARB;
PFNWGLMAKECONTEXTCURRENTARBPROC   wglMakeContextCurrentARB;
internal bool load_gl_win_procs() {
	load_gl_proc(PFNWGLCREATECONTEXTATTRIBSARBPROC, wglCreateContextAttribsARB);
	load_gl_proc(PFNWGLCHOOSEPIXELFORMATARBPROC,    wglChoosePixelFormatARB);
	load_gl_proc(PFNWGLMAKECONTEXTCURRENTARBPROC,   wglMakeContextCurrentARB);
	return true;
}

//---Window creation and handling
internal LRESULT __stdcall window_callback(HWND handle,
                                          UINT msg,
                                          WPARAM wParam,
                                          LPARAM lParam) {
	persist bool lock_cursor_on_focus = false;
	switch (msg) {
		case WM_SETFOCUS:
			game_state->cursor.is_locked = lock_cursor_on_focus;
			platform_state.game_window.in_focus = true;
			break;
		case WM_KILLFOCUS:
			lock_cursor_on_focus = game_state->cursor.is_locked;
			game_state->cursor.is_locked = false;
			platform_state.game_window.in_focus = false;
			break;
		case WM_INPUT:
			if (platform_state.game_window.in_focus) {
				RAWINPUT indata;
				UINT indataSize = sizeof(indata);
				GetRawInputData((HRAWINPUT)lParam,
				                RID_INPUT,
				                (BYTE*)&indata,
				                &indataSize,
				                sizeof(RAWINPUTHEADER));
				if (indata.header.dwType == RIM_TYPEMOUSE) {
					int32 mmuRelMotion[] = {
						indata.data.mouse.lLastX,
						indata.data.mouse.lLastY
					};
					handle_mouse_move_relative(mmuRelMotion);
				}
			}
			break;
		case WM_MOUSEMOVE:
			if (platform_state.game_window.in_focus) {
				int32 px_cursor_pos[] = {
					GET_X_LPARAM(lParam),
					GET_Y_LPARAM(lParam)
				};
				handle_mouse_move(px_cursor_pos);
			}
			break;
		case WM_CLOSE:
		case WM_QUIT:
			ExitProcess(0);
			break;
		case WM_GETMINMAXINFO:
			//Normally window resolution is capped to stop you from going offscreen
			//so increase the maximum resolution.
			DefWindowProc(handle, msg, wParam, lParam);
			{
				MINMAXINFO *pmmi = (MINMAXINFO*)lParam;
				pmmi->ptMaxTrackSize.x *= 2;
				pmmi->ptMaxTrackSize.y *= 2;
			}
			break;
		default:
			return DefWindowProc(handle, msg, wParam, lParam);
	}
	return 1;
}


internal BOOL __stdcall monitor_info_callback(HMONITOR monitor,
                                              HDC deviceContext,
                                              LPRECT screenRect,
                                              LPARAM unused) {
	(void)monitor;
	(void)deviceContext;
	(void)unused;
	MONITORINFO info;
	GetMonitorInfo(monitor, &info);
	if (info.dwFlags & MONITORINFOF_PRIMARY) {
		platform_state.iprimary_monitor = platform_state.monitor_rects.len();
	}
	platform_state.monitor_rects.push(*screenRect);
	return true;
}

WNDCLASSEXA window_class;
bool create_game_window() {
	//Create a rect for window dimensions
	//Put window in center of screen with resolution pxWinSizeX x pxWinSizeY
	auto& px_screen = platform_state.monitor_rects[platform_state.iprimary_monitor];
	auto& px_window_size = platform_state.game_window.px_size;
	RECT window_rect;
	zero(window_rect);
	window_rect.left = px_screen.left
		             + (px_screen.right - px_screen.left - platform_state.game_window.px_size[0]) / 2;
	window_rect.top = px_screen.top
		            + (px_screen.bottom - px_screen.top - platform_state.game_window.px_size[1]) / 2;
	window_rect.right = window_rect.left + px_window_size[0];
	window_rect.bottom = window_rect.top + px_window_size[1];
	AdjustWindowRect(&window_rect, WS_OVERLAPPEDWINDOW, false);
	
	platform_state.game_window.handle = CreateWindowExA(0,
	                                                    "d",
	                                                    "Don't Blink",
	                                                    WS_OVERLAPPEDWINDOW,
	                                                    window_rect.left,
	                                                    window_rect.top,
	                                                    window_rect.right - window_rect.left,
	                                                    window_rect.bottom - window_rect.top,
	                                                    nullptr,
	                                                    nullptr,
	                                                    window_class.hInstance,
	                                                    nullptr);
	if (platform_state.game_window.handle) {
		//Calculate our cursor lock region
		platform_state.game_window.screen_cursor_lock_region = window_rect;
		MapWindowPoints(platform_state.game_window.handle,
		                nullptr, //Map to screen coordinates
		                (POINT*)&window_rect, //RECT = POINT[2]
		                2);
		return true;
	}
	return false;
}

//---OpenGL context initialization
//@todo nicer context initialization with better error handling
void create_gl_context(HDC& outDeviceContext, HGLRC& outGLContext) {
	//Initialize window for dummy context
	if (create_game_window()) {
		//---OpenGL initialization
		auto deviceContext = GetDC(platform_state.game_window.handle);
		assert(deviceContext);
		PIXELFORMATDESCRIPTOR pxFormatDesc = {
			sizeof(PIXELFORMATDESCRIPTOR),                  //size
			1,                                              //version
			PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL         //flags
			| PFD_DOUBLEBUFFER | PFD_GENERIC_ACCELERATED,
			PFD_TYPE_RGBA,                                  //pixel type
			32,                                             //pixel bits
			8,                                              //red bits
			0,                                              //red shift
			8,                                              //green bits
			0,                                              //green shift
			8,                                              //blue bits
			0,                                              //blue shift
			8,                                              //alpha bits
			0,                                              //alpha shift
			0,                                              //accum bits
			0,                                              //accum red bits
			0,                                              //accum green bits
			0,                                              //accum blue bits
			0,                                              //accum alpha bits
			0,                                              //depth bits
			0,                                              //stencil bits
			0,                                              //auxilary buffers
			0,                                              //layer type
			0,                                              //reserved
			0,                                              //layer mask
			0,                                              //visible mask
			0,                                              //damage mask
		};
		int32 pxForm = ChoosePixelFormat(deviceContext, &pxFormatDesc);
		if (pxForm != -1) {
			SetPixelFormat(deviceContext, pxForm, &pxFormatDesc);

			//Create a simple old rendering context
			if (auto glContext = wglCreateContext(deviceContext)) {
				wglMakeCurrent(deviceContext, glContext);
			
				//Try to create a modern context
				bool madeAdvContext = false;
				if (load_gl_win_procs()) {
					//Now get a proper modern context
					const int iAttribIList[] = {
						WGL_DRAW_TO_WINDOW_ARB, GL_TRUE,
						WGL_SUPPORT_OPENGL_ARB, GL_TRUE,
						WGL_DOUBLE_BUFFER_ARB, GL_TRUE,
						WGL_PIXEL_TYPE_ARB, WGL_TYPE_RGBA_ARB,
						WGL_COLOR_BITS_ARB, 32,
						WGL_DEPTH_BITS_ARB, 24,
						0,        //End
					};
					int32 pixelFormat;
					UINT numPixelFormatsReturned;
					if (wglChoosePixelFormatARB(deviceContext,
					                            iAttribIList,
					                            nullptr,
					                            1,
					                            &pixelFormat,
					                            &numPixelFormatsReturned)
					    && numPixelFormatsReturned > 0) {
						//Destroy legacy objects
						wglMakeCurrent(nullptr, nullptr);
						wglDeleteContext(glContext);
						DestroyWindow(platform_state.game_window.handle);
					
						//Setup new pixel format
						create_game_window();
						assert(platform_state.game_window.handle);
						deviceContext = GetDC(platform_state.game_window.handle);
						assert(deviceContext);
						DescribePixelFormat(deviceContext, pixelFormat, sizeof(PIXELFORMATDESCRIPTOR), &pxFormatDesc);
						auto worked = SetPixelFormat(deviceContext,
						                             pixelFormat,
						                             &pxFormatDesc); //Ignored
						assert(worked);

						//Create extended context
						int glAdvContextAttribList[] = {
							WGL_CONTEXT_MAJOR_VERSION_ARB, 3,
							WGL_CONTEXT_MINOR_VERSION_ARB, 3,
							WGL_CONTEXT_FLAGS_ARB, WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB | WGL_CONTEXT_DEBUG_BIT_ARB,
							WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
							0
						};
						if (glContext = wglCreateContextAttribsARB(deviceContext,
						                                           nullptr,
						                                           glAdvContextAttribList)) {
							auto worked1 = wglMakeCurrent(deviceContext, glContext);
							assert(worked1);
							madeAdvContext = true;
						}
						//BUG: if we fail to create the advanced context we're going to not have a context set and the game is gonna crash
					}
				}
				if (!madeAdvContext) {
					game_state->log.write_str("Non-fatal error: advanced context could not be created.\n");
					logOSError();
					game_state->log.write_str("Using old fashioned context.\n");
				}
				
				//Load OpenGL procedures afterwards
				outDeviceContext = deviceContext;
				outGLContext = glContext;
				return;
			} else {
				game_state->log.write_str("Failed to create an OpenGL context.\n");
			}
		} else {
			game_state->log.write_str("Failed to create a pixel format.\n");
		}
	} else {
	game_state->log.write_str("Failed to open a window.\n");
	}
	logOSError();
	MessageBoxA(nullptr,
	            "Failed to initialize OpenGL, make sure your system supports at least version 3.3.\n"
	            "Updating your graphics drivers may resolve the issue.\n"
	            "Check the log (DontBlink/log.txt) for more details.\n",
	            "Fatal Error",
	            MB_OK | MB_ICONERROR);
	ExitProcess(0);
}

Game_Functions_Type* load_game_dll(bool hotload) {
	if (platform_state.game_dll_handle) {
		FreeLibrary(platform_state.game_dll_handle);
	}

	//Wait for all visual studio to be done building the game dll
	//This may infinitely loop if it can't ever get access
	//but thats okay since its dev code
	HANDLE dll_file_handle;
	while (true) {
		dll_file_handle = CreateFile(platform_state.dll_path.b,
		                             GENERIC_READ,
		                             FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
		                             nullptr,
		                             OPEN_EXISTING,
		                             0,
		                             0);
		if (dll_file_handle != INVALID_HANDLE_VALUE) {
			break;
		}
		auto last_error = GetLastError();
		if (last_error != ERROR_FILE_NOT_FOUND && last_error != ERROR_SHARING_VIOLATION) {
			logOSError(); //@todo I think GetLastError resets, so we should make this pass in the error code
			platform_error_exit("Couldn't access game dll, not a sharing violation or file not found.");
		}
	}
	CloseHandle(dll_file_handle);
	
	const char* error_exit_str = nullptr;
	if (CopyFileA(platform_state.dll_path.b,
	              platform_state.copy_dll_path.b,
	              false)) { //Overwrite if already existing
		platform_state.game_dll_handle = LoadLibraryA(platform_state.copy_dll_path.b);
		if (platform_state.game_dll_handle) {
			exchange_state_type* exchange_state =
				(exchange_state_type*)GetProcAddress(platform_state.game_dll_handle,
				                                     "exchange_state");
			if (exchange_state) {
				//---Platform functions given to game state
				game_state->platform_update_file = &platform_update_file;
				game_state->platform_read_file = &platform_read_file;
				game_state->platform_error_exit = &platform_error_exit;
				game_state->gui_context.IO.MemAllocFn = &gui_alloc_wrapper;
				game_state->gui_context.IO.MemFreeFn = &gui_free_wrapper;
				auto* game_functions = exchange_state(game_state);
				if (game_functions) {
					if (hotload) {
						game_functions->init_game_hotloaded();
					}
					return game_functions;
				} else {
					error_exit_str = "run game not returned by exchange_state!";
				}
			} else {
				error_exit_str = "exchange_state not found in game library!";
			}
		} else {
			error_exit_str = "game library not found!";
		}
	} else {
		error_exit_str = "dll copy operation failed.";
	}
	logOSError(); //@rename 
	platform_error_exit(error_exit_str);
	return nullptr;
}			

//---Windows entrypoint
int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {	
	(void)hPrevInstance;
	(void)lpCmdLine;

	//---Memory initialization
	platform_state.heap.init();
	auto memory_block = platform_state.heap.alloc_block(memory_size);
	if (!memory_block.b) {
		platform_error_exit("Couldn't allocate memory!");
	}
	
	game_state = init_game_memory_and_log(memory_block.b);

	//---Game executable and DLL path handling
	auto& heap_stack = game_state->heap_stack;
	//First copy the existing DLL over
	char executable_path_b[MAX_PATH];
	//0 means ourselves i.e. DontBlinkWin
	auto executable_path_len = GetModuleFileNameA(0, executable_path_b, MAX_PATH);
	const_str executable_path = const_str(executable_path_b, executable_path_len);
	fint last_slash = -1;
	for (auto i = (fint)executable_path.len - 1; i >= 0; i--) {
		if (executable_path[i] == '\\') {
			last_slash = i;
			break;
		}
	}
	if (last_slash == -1) {
		platform_error_exit("invalid path of game executable.");
	}
	auto executable_dir = executable_path.sub_array((fuint)last_slash + 1);
	const_str dll_name = "DontBlinkGame.dll";
	const_str dll_path_strings[] = {
		executable_dir,
		dll_name,
	};

	const_str copy_dll_path_strings[] = {
		executable_dir,
		"temp_",
		dll_name,
	};
	platform_state.dll_path = null_terminate(str_cat(dll_path_strings, heap_stack), heap_stack).b;
	platform_state.copy_dll_path = null_terminate(str_cat(copy_dll_path_strings, heap_stack), heap_stack).b;

	//Load the game DLL for the first time
	auto game_functions = load_game_dll(false);
			
#ifdef dblinkDev
	//Setup search path for dev builds
	array<uint8> search_path_file_buffer;
	auto search_path_file = platform_read_file("searchPath.txt");
	if (search_path_file) {
		game_state->search_path = fox_interp_cast(const_str, search_path_file->data);
	}
#endif

	//---Window Initialization
	//Get all monitors and store info
	use_as_array(game_state->heap_stack, platform_state.monitor_rects);
	EnumDisplayMonitors(nullptr, nullptr, &monitor_info_callback, 0);
	platform_state.game_window.px_size[0] = 1280;
	platform_state.game_window.px_size[1] = 720;

	//Setup window class
	window_class.cbSize = sizeof(WNDCLASSEXA);
	window_class.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
	window_class.lpfnWndProc = &window_callback;
	window_class.hInstance = hInstance;
	window_class.lpszClassName = "d";
	window_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
	auto success = RegisterClassExA(&window_class);
	assert(success);

	//---OpenGL initialization
	HDC device_context;
	HGLRC gl_context;
	create_gl_context(device_context, gl_context); //Exits if unsuccessful
	ShowWindow(platform_state.game_window.handle, nCmdShow);
	UpdateWindow(platform_state.game_window.handle);

	//---Windows input initialization
	RAWINPUTDEVICE raw_mouse = {};
	raw_mouse.usUsagePage = 0x01;
	raw_mouse.usUsage = 0x02;
	raw_mouse.dwFlags = RIDEV_INPUTSINK;
	raw_mouse.hwndTarget = platform_state.game_window.handle;
	auto mouse_registered = RegisterRawInputDevices(&raw_mouse, 1, sizeof(RAWINPUTDEVICE));
	assert(mouse_registered); //@todo error handling for this

	//---Initialize the game segment
	game_functions->init_game();
	game_functions->init_game_hotloaded();
	platform_state.game_dll_last_write_time = get_file_last_write_time(platform_state.dll_path.b);

	//---Main loop
	uint64 cps_timer_freq;
	uint64 cycles_start;
	uint64 cycles_accumulator;
	float saccum;
	QueryPerformanceFrequency((LARGE_INTEGER*)&cps_timer_freq);
	QueryPerformanceCounter((LARGE_INTEGER*)&cycles_start);
	while (true) {
		//---Handle all input
		MSG msg;
		if (PeekMessageA(&msg, platform_state.game_window.handle, 0, 0, PM_REMOVE)) {
			//@todo might be a more performant way to do this
			//TranslateMessage might be unnecessary or even a hinderance
			//if we want to allow the user to bind controls to keys we dont usually handle
			//Also can we just manually dispatchmessage by calling windowProc?
			TranslateMessage(&msg);
			DispatchMessageA(&msg);
		}
		if (platform_state.game_window.in_focus) {
			update_input();
		}
        if (game_state->cursor.is_locked && !game_state->cursor.was_locked) {
	        ClipCursor(&platform_state.game_window.screen_cursor_lock_region);
	        ShowCursor(false);
        } else if (!game_state->cursor.is_locked && game_state->cursor.was_locked) {
	        ClipCursor(nullptr);
	        ShowCursor(true);
        }
        game_state->cursor.was_locked = game_state->cursor.is_locked;
		
		//---Update timer
		QueryPerformanceCounter((LARGE_INTEGER*)&cycles_accumulator);
		saccum = (float)(cycles_accumulator - cycles_start) / cps_timer_freq;

		//---Run game
		if (game_functions->run_game(saccum)) {
			SwapBuffers(device_context);
		}

		//---Hotload code if necessary
		auto last_write_time = get_file_last_write_time(platform_state.dll_path.b);
		if (CompareFileTime(&last_write_time, &platform_state.game_dll_last_write_time) != 0) {
			//Reload game DLL
			platform_state.game_dll_last_write_time = last_write_time;
			game_functions = load_game_dll(true);
		}
	}
}
