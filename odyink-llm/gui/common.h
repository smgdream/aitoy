#ifndef ODYINK_GUI_COMMON_H
#define ODYINK_GUI_COMMON_H

#include <SDL3/SDL.h>
#include "imgui.h"

#include <functional>
#include <string>
#include <vector>

namespace odygui {

struct DroppedFile {
	std::string path;
	float x = 0.0f;
	float y = 0.0f;
};

class Shell {
public:
	bool init(const char *title, const char *ini_file
		, int width = 1280, int height = 800);
	void shutdown();
	bool begin_frame(void);
	void end_frame(void);

	SDL_Window *window(void) const { return window_; }
	bool ini_existed(void) const { return ini_existed_; }
	std::vector<DroppedFile> take_dropped_files(void);

private:
	SDL_Window *window_ = NULL;
	SDL_GLContext gl_context_ = NULL;
	std::string ini_file_;
	bool ini_existed_ = false;
	bool quit_ = false;
	bool imgui_ready_ = false;
	bool gl_ready_ = false;
	bool sdl_ready_ = false;
	std::vector<DroppedFile> dropped_files_;
};

ImGuiID draw_dock_host(const char *dockspace_id
	, const std::function<void()> &menu);
void build_dock_layout(ImGuiID dockspace_id, const char *left
	, const char *center, const char *bottom);
int run_capture(const std::function<int()> &fn, std::string &output);
bool read_text_file(const std::string &fpath, std::string &content);

} // namespace odygui

#endif
