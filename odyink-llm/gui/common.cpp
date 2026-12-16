#include "common.h"

#include <SDL3/SDL_main.h>
#include <SDL3/SDL_opengl.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_opengl3.h>
#include <imgui_internal.h>

#include <filesystem>
#include <fstream>
#include <sstream>

#ifdef _WIN32
#include <io.h>
#define ODY_DUP _dup
#define ODY_DUP2 _dup2
#define ODY_CLOSE _close
#define ODY_FILENO _fileno
#else
#include <unistd.h>
#define ODY_DUP dup
#define ODY_DUP2 dup2
#define ODY_CLOSE close
#define ODY_FILENO fileno
#endif

namespace odygui {

bool Shell::init(const char *title, const char *ini_file, int width, int height)
{
	ini_file_ = ini_file;
	ini_existed_ = std::filesystem::exists(ini_file_);
	dropped_files_.clear();

	SDL_SetMainReady();
	if (!SDL_Init(SDL_INIT_VIDEO)) {
		fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
		return false;
	}
	sdl_ready_ = true;

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
	SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

	window_ = SDL_CreateWindow(title, width, height
		, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
	if (window_ == NULL) {
		fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
		shutdown();
		return false;
	}

	gl_context_ = SDL_GL_CreateContext(window_);
	if (gl_context_ == NULL) {
		fprintf(stderr, "SDL_GL_CreateContext: %s\n", SDL_GetError());
		shutdown();
		return false;
	}
	gl_ready_ = true;
	if (!SDL_GL_MakeCurrent(window_, gl_context_)) {
		fprintf(stderr, "SDL_GL_MakeCurrent: %s\n", SDL_GetError());
		shutdown();
		return false;
	}
	SDL_GL_SetSwapInterval(1);

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	imgui_ready_ = true;

	ImGuiIO &io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	io.IniFilename = ini_file_.c_str();

	ImGui::StyleColorsDark();

	if (!ImGui_ImplSDL3_InitForOpenGL(window_, gl_context_)) {
		fprintf(stderr, "ImGui_ImplSDL3_InitForOpenGL failed\n");
		shutdown();
		return false;
	}
	if (!ImGui_ImplOpenGL3_Init("#version 330")) {
		fprintf(stderr, "ImGui_ImplOpenGL3_Init failed\n");
		shutdown();
		return false;
	}
	return true;
}

void Shell::shutdown(void)
{
	if (imgui_ready_) {
		ImGui_ImplOpenGL3_Shutdown();
		ImGui_ImplSDL3_Shutdown();
		ImGui::DestroyContext();
		imgui_ready_ = false;
	}
	if (gl_ready_ && window_ != NULL) {
		SDL_GL_DestroyContext(gl_context_);
		gl_ready_ = false;
	}
	if (window_ != NULL) {
		SDL_DestroyWindow(window_);
		window_ = NULL;
	}
	if (sdl_ready_) {
		SDL_Quit();
		sdl_ready_ = false;
	}
	gl_context_ = NULL;
	dropped_files_.clear();
	quit_ = false;
	return;
}

bool Shell::begin_frame(void)
{
	SDL_Event event;

	while (SDL_PollEvent(&event)) {
		ImGui_ImplSDL3_ProcessEvent(&event);
		if (event.type == SDL_EVENT_QUIT)
			quit_ = true;
		if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED
		 && window_ != NULL
		 && event.window.windowID == SDL_GetWindowID(window_))
			quit_ = true;
		if (event.type == SDL_EVENT_DROP_FILE
		 && event.drop.data != NULL
		 && window_ != NULL
		 && event.drop.windowID == SDL_GetWindowID(window_))
			dropped_files_.push_back({event.drop.data
				, event.drop.x, event.drop.y});
	}
	if (quit_)
		return false;

	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplSDL3_NewFrame();
	ImGui::NewFrame();
	return true;
}

std::vector<DroppedFile> Shell::take_dropped_files(void)
{
	std::vector<DroppedFile> files;
	files.swap(dropped_files_);
	return files;
}

void Shell::end_frame(void)
{
	ImGui::Render();

	int w = 0;
	int h = 0;
	SDL_GetWindowSizeInPixels(window_, &w, &h);
	glViewport(0, 0, w, h);
	glClearColor(0.10f, 0.10f, 0.10f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
	SDL_GL_SwapWindow(window_);
	return;
}

ImGuiID draw_dock_host(const char *dockspace_id
	, const std::function<void()> &menu)
{
	ImGuiViewport *viewport = ImGui::GetMainViewport();
	ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar
		| ImGuiWindowFlags_NoCollapse
		| ImGuiWindowFlags_NoResize
		| ImGuiWindowFlags_NoMove
		| ImGuiWindowFlags_NoDocking
		| ImGuiWindowFlags_NoBringToFrontOnFocus
		| ImGuiWindowFlags_NoNavFocus
		| ImGuiWindowFlags_NoSavedSettings
		| ImGuiWindowFlags_MenuBar;

	ImGui::SetNextWindowPos(viewport->WorkPos);
	ImGui::SetNextWindowSize(viewport->WorkSize);
	ImGui::SetNextWindowViewport(viewport->ID);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	ImGui::Begin("OdyinkDockHost", NULL, flags);
	ImGui::PopStyleVar(3);

	if (ImGui::BeginMenuBar()) {
		menu();
		ImGui::EndMenuBar();
	}

	ImGuiID dockspace = ImGui::GetID(dockspace_id);
	ImGui::DockSpace(dockspace, ImVec2(0.0f, 0.0f)
		, ImGuiDockNodeFlags_None);
	ImGui::End();
	return dockspace;
}

void build_dock_layout(ImGuiID dockspace_id, const char *left
	, const char *center, const char *bottom)
{
	ImGuiViewport *viewport = ImGui::GetMainViewport();
	ImGuiID main_id = dockspace_id;
	ImGuiID left_id;
	ImGuiID bottom_id;

	ImGui::DockBuilderRemoveNode(dockspace_id);
	ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
	ImGui::DockBuilderSetNodeSize(dockspace_id, viewport->WorkSize);

	left_id = ImGui::DockBuilderSplitNode(main_id, ImGuiDir_Left
		, 0.30f, NULL, &main_id);
	bottom_id = ImGui::DockBuilderSplitNode(main_id, ImGuiDir_Down
		, 0.28f, NULL, &main_id);

	ImGui::DockBuilderDockWindow(left, left_id);
	ImGui::DockBuilderDockWindow(center, main_id);
	ImGui::DockBuilderDockWindow(bottom, bottom_id);
	ImGui::DockBuilderFinish(dockspace_id);
	return;
}

bool read_text_file(const std::string &fpath, std::string &content)
{
	std::ifstream in(fpath, std::ios::binary);

	if (!in)
		return false;
	std::ostringstream buffer;
	buffer << in.rdbuf();
	content = buffer.str();
	return true;
}

int run_capture(const std::function<int()> &fn, std::string &output)
{
	FILE *tmp;
	int saved_out;
	int saved_err;
	int rc;

	output.clear();
	fflush(stdout);
	fflush(stderr);

	tmp = tmpfile();
	if (tmp == NULL)
		return fn();

	saved_out = ODY_DUP(ODY_FILENO(stdout));
	saved_err = ODY_DUP(ODY_FILENO(stderr));
	if (saved_out < 0 || saved_err < 0) {
		if (saved_out >= 0)
			ODY_CLOSE(saved_out);
		if (saved_err >= 0)
			ODY_CLOSE(saved_err);
		fclose(tmp);
		return fn();
	}

	ODY_DUP2(ODY_FILENO(tmp), ODY_FILENO(stdout));
	ODY_DUP2(ODY_FILENO(tmp), ODY_FILENO(stderr));
	rc = fn();
	fflush(stdout);
	fflush(stderr);
	ODY_DUP2(saved_out, ODY_FILENO(stdout));
	ODY_DUP2(saved_err, ODY_FILENO(stderr));
	ODY_CLOSE(saved_out);
	ODY_CLOSE(saved_err);

	rewind(tmp);
	for (;;) {
		char buffer[4096];
		size_t n = fread(buffer, 1, sizeof buffer, tmp);

		if (n == 0)
			break;
		output.append(buffer, n);
	}
	fclose(tmp);
	return rc;
}

} // namespace odygui
