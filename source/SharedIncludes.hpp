//Ignored warnings
#ifdef _MSC_VER
#	pragma warning(disable : 4201)
#	pragma warning(disable : 4003)
#	pragma warning(disable : 4706)
#	pragma warning(disable : 4244)
#	pragma warning(disable : 4996)
#	pragma warning(disable : 4239)
#endif

#include "json.hpp"
using json = nlohmann::json;
#include <iostream>
#include <iomanip>
#include <fstream>
#include <string>
#include <cstdlib>

//---Includes
//Library includes
#ifdef _MSC_VER
#	include <Windows.h>
#	include <windowsx.h>
#	include <Xinput.h>
#endif

#include "assimp/Importer.hpp"
#include "assimp/scene.h"
#include "assimp/postprocess.h"

//GL
#include "gl/gl.h"
#include "gl/glext.h"
#ifdef _MSC_VER
#	include "gl/wglext.h"
#endif
#define GLM_ENABLE_EXPERIMENTAL
#include "glm/glm.hpp"
#include "glm/gtx/transform.hpp"
#include "glm/gtx/euler_angles.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/matrix_access.hpp"
#include "glm/gtc/quaternion.hpp"
#include "glm/gtx/quaternion.hpp"
#include "glm/gtx/compatibility.hpp"
#include "glm/gtc/type_ptr.hpp"

//ImGUI
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "imgui/imconfig.h"

//AL
#include <OpenAL/al.h>
#include <OpenAL/alc.h>
#include <OpenAL/alut.h>
#include <ogg/ogg.h>
#include <vorbis/codec.h>
#include <vorbis/vorbisenc.h>
#include <vorbis/vorbisfile.h>

//@todo probably move this to cmake or another file like BuildOptions or something
//@todo make sure game works without this defined and in release mode
//@rename db_dev_build
#define dblinkDev //Development build

#define STBI_FAILURE_USERMSG //Use error messsages intended for users, not programmers
#define STB_IMAGE_IMPLEMENTATION
#include "stb/stb_image.h"

//Foxlib
#define foxLib64
#include "FoxLib/FoxLib.hpp"

//Shared includes
#include "GameInput.hpp"

//Platform parameters
//@todo constexpr, move these??
#define SOURCES_PER_LAYER 16
#define DEFAULT_STREAM_CHUNK 48000
#define BUFFERS_PER_SOURCE 2

#define MAX_ENTITIES_PER_LAYER 2

//Prototypes
struct ST;
struct SRT;
struct ImGuiIO;
struct Analog_Control;
struct Digital_Control;
glm::mat4 mat4_from_srt(const SRT& t);
glm::mat4 mat4_from_st(const ST& t);
void load_editor();
void save_editor();
void load_game_data_from_disk();
void save_game_data_to_disk();

#ifdef _MSC_VER
#	include "WinShared.hpp"
#endif

//Game headers
#include "SavedData.hpp"
#include "Sound.hpp"
#include "Texture.hpp"
#include "Lighting.hpp"
#include "Math.hpp"
#include "Sandbox.hpp"
#include "Camera.hpp"
#include "Shader.hpp"
#include "Mesh.hpp"
#include "AssetTable.hpp"
#include "SRT.hpp"
#include "Draw.hpp"
#include "Collider.hpp"
#include "Console.hpp"
#include "Entity.hpp"
#include "Editor.hpp"
#include "Physics.hpp"
#include "EmptySandbox.hpp"
#include "MinkowskiVisualizer.hpp"
#include "AISandbox.hpp"

#include "GameShared.hpp"

#ifdef db_game_segment
#	include "Serialization.hpp"
#	include "AssetTableFunctions.hpp"
#	include "ShaderFunctions.hpp"
#	include "DrawFunctions.hpp"
#	include "dbImGui.hpp"
#	include "SandboxFunctions.hpp"
#	include "ConsoleFunctions.hpp"
#	include "ColliderFunctions.hpp"
#	include "EntityFunctions.hpp"
#	include "EditorFunctions.hpp"
#	include "PhysicsFunctions.hpp"
#	include "MinkowskiVisualizerFunctions.hpp"
#	include "MeshFunctions.hpp"
#	include "AISandboxFunctions.hpp"
#	include "EmptySandboxFunctions.hpp"
#	include "GameInputFunctions.hpp"
#endif

#include "GameSharedFunctions.hpp"
