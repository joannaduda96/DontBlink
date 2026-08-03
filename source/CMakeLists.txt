cmake_minimum_required(VERSION 3.8)

project(DontBlink CXX)

#Grab all headers
file(GLOB_RECURSE header_files RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" "*.hpp" "*.h")
#Grab ImGui source files
set(im_gui_source "${CMAKE_CURRENT_SOURCE_DIR}/../thirdParty/imgui/imgui.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../thirdParty/ImGui/imgui_demo.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../thirdParty/ImGui/imgui_draw.cpp")
#Setup game vs platform segment files, we only include headers in game
#regardless of which segment they are used in 
#because its easier to read in a visual studio project without explicitly separating them in code
set(game_files "${im_gui_source}" "${header_files}" "${CMAKE_CURRENT_SOURCE_DIR}/Game.cpp")
set(win_files "${CMAKE_CURRENT_SOURCE_DIR}/WinDontBlink.cpp")

include_directories("${CMAKE_CURRENT_SOURCE_DIR}")
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/../thirdParty")
link_directories("${CMAKE_CURRENT_SOURCE_DIR}/../thirdParty/lib")

#Compile them to an executable and a dll
add_executable(DontBlinkWin WIN32 "${win_files}")
add_library(DontBlinkGame SHARED "${game_files}")
set_target_properties(DontBlinkWin PROPERTIES LINKER_LANGUAGE CXX)
set_target_properties(DontBlinkGame PROPERTIES LINKER_LANGUAGE CXX)

#Load libraries (must come after add_executable)
target_link_libraries(DontBlinkWin OpenGL32)
target_link_libraries(DontBlinkWin Xinput9_1_0)
target_link_libraries(DontBlinkWin assimp)
target_link_libraries(DontBlinkWin OpenAL32)
target_link_libraries(DontBlinkWin libogg_static)
target_link_libraries(DontBlinkWin libvorbis_static)
target_link_libraries(DontBlinkWin libvorbisfile_static)
target_link_libraries(DontBlinkWin zlibstatic)

target_link_libraries(DontBlinkGame OpenGL32)
target_link_libraries(DontBlinkGame Xinput9_1_0)
target_link_libraries(DontBlinkGame assimp)
target_link_libraries(DontBlinkGame OpenAL32)
target_link_libraries(DontBlinkGame libogg_static)
target_link_libraries(DontBlinkGame libvorbis_static)
target_link_libraries(DontBlinkGame libvorbisfile_static)
target_link_libraries(DontBlinkGame zlibstatic)

#Warning level 4
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W4")

#export exchange_state to support hotloading
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} /EXPORT:exchange_state /INCREMENTAL:NO")

#this sets the name of the pdb so it's different everytime
#that way we can do hotloading without overwriting an in-use PDB
set_target_properties(DontBlinkGame PROPERTIES LINK_FLAGS "/PDB:\$(OutDir)\$(TargetName)-\$([System.DateTime]::Now.ToString(\"HH_mm_ss_fff\")).pdb")

#link CRT statically
string(REGEX REPLACE "/MDd" "/MTd" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
string(REGEX REPLACE "/MD" "/MT" CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}")

#run program in build dir when running from visual studio
set_target_properties(DontBlinkWin PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_BINARY_DIR}")

#Remove visual studio header vs source file folders ("filters"/"source groups")
foreach(src ${game_files} ${win_files})
  source_group("\\\\" FILES ${src}) 
endforeach()

message(STATUS "General flags: ${CMAKE_CXX_FLAGS}")
message(STATUS "Debug flags: ${CMAKE_CXX_FLAGS_DEBUG}")
message(STATUS "Release flags: ${CMAKE_CXX_FLAGS_RELEASE}")
