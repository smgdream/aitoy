#include "common.h"
#include "libody.h"

#include <imgui.h>

#include <cctype>
#include <cstring>
#include <string>
#include <vector>

namespace {

const char *kConfigFile = "./ody.conf";

void collect_doc(Laparc *doc, void *ctx)
{
	static_cast<std::vector<Laparc *> *>(ctx)->push_back(doc);
	return;
}

std::string normalize_input(const char *raw)
{
	std::string s = raw != NULL ? raw : "";
	size_t beg = 0;
	size_t end = s.size();

	while (beg < s.size()
	 && (isspace((unsigned char)s[beg]) || s[beg] == '\''
	  || s[beg] == '"'))
		++beg;
	while (end > beg
	 && (isspace((unsigned char)s[end - 1]) || s[end - 1] == '\''
	  || s[end - 1] == '"'))
		--end;
	s = s.substr(beg, end - beg);
	for (char &c : s) {
		if (c == '\\')
			c = '/';
	}
	return s;
}

} // namespace


class ServerGui {
public:
	bool need_layout = true;
	bool running = true;

	bool init();
	void shutdown();
	void handle_dropped_files(const std::vector<odygui::DroppedFile> &files);
	void draw();

private:
	Odyconf *conf_ = NULL;
	bool started_ = false;
	char setup_path_[SIZE_BIG + 1] = "./odydata/";
	char setup_editor_[SIZE_BIG + 1] = "";
	char search_[TITLE_MAX_LEN + 1] = "";
	bool has_selection_ = false;
	uint32_t selected_id_ = 0;
	bool show_import_ = false;
	char import_path_[SIZE_BIG + 1] = "";
	char import_title_[TITLE_MAX_LEN + 1] = "";
	bool show_rename_ = false;
	char rename_title_[TITLE_MAX_LEN + 1] = "";
	bool show_delete_ = false;
	bool show_about_ = false;
	bool show_reinstall_ = false;
	bool show_run_output_ = false;
	std::vector<odygui::DroppedFile> pending_drops_;
	std::string dialog_status_;
	std::string status_;
	std::string run_output_;
	std::string content_;
	std::string content_error_;
	bool content_loaded_ = false;
	std::string log_text_;
	double log_refresh_at_ = 0.0;

	void draw_setup();
	void draw_menu();
	void draw_documents();
	void draw_document();
	void draw_log();
	void draw_modals();
	void draw_import_modal();
	void draw_rename_modal();
	void draw_delete_modal();
	void draw_reinstall_modal();
	void draw_about_modal();
	void draw_run_output_modal();

	void open_import();
	void open_rename();
	void open_delete();
	void open_reinstall();
	void validate_selection();
	void select_document(uint32_t id);
	void load_content();
	bool install_server(const char *raw_path, const char *raw_editor);
};


bool ServerGui::init()
{
	conf_ = ocfg_create();
	if (conf_ == NULL) {
		status_ = "Out of memory";
		return false;
	}

	if (fexist(kConfigFile)
	 && ody_store_reload(conf_, kConfigFile) == 0) {
		started_ = true;
		status_ = "Odyink library loaded";
		return true;
	}

	started_ = false;
	if (fexist(kConfigFile)) {
		if (ocfg_data_dir(conf_)[0] != '\0')
			snprintf(setup_path_, sizeof setup_path_, "%s"
				, ocfg_data_dir(conf_));
		status_ = "Failed to load index. Reinstall or check ody.conf.";
	}
	else {
		status_ = "Welcome to Odyink Server";
	}
	return true;
}

void ServerGui::shutdown()
{
	if (conf_ != NULL) {
		if (started_) {
			ody_store_save(conf_);
			ody_store_unload(conf_);
		}
		ocfg_free(conf_);
		conf_ = NULL;
	}
	started_ = false;
	return;
}

void ServerGui::draw()
{
	if (!started_) {
		draw_setup();
		return;
	}

	ImGuiID dockspace = odygui::draw_dock_host("OdyinkServerDock"
		, [this]() { draw_menu(); });
	if (need_layout) {
		odygui::build_dock_layout(dockspace, "Documents"
			, "Document", "Log");
		need_layout = false;
	}

	validate_selection();
	draw_documents();
	draw_document();
	draw_log();
	draw_modals();
	return;
}

void ServerGui::handle_dropped_files(const std::vector<odygui::DroppedFile> &files)
{
	if (!started_ || files.empty())
		return;
	pending_drops_.insert(pending_drops_.end()
		, files.begin(), files.end());
	return;
}

bool ServerGui::install_server(const char *raw_path, const char *raw_editor)
{
	char data_path[SIZE_BIG + 1];
	Odyconf *tmp;
	std::string path = normalize_input(raw_path);
	bool was_started = started_;

	if (path.empty())
		path = "./odydata/";
	if (path.size() > SIZE_BIG) {
		status_ = "Data path is too long";
		return false;
	}
	if (raw_editor != NULL && strlen(raw_editor) > SIZE_BIG) {
		status_ = "Editor command is too long";
		return false;
	}
	strcpy(data_path, path.c_str());

	tmp = ocfg_create();
	if (tmp == NULL) {
		status_ = "Out of memory";
		return false;
	}
	ocfg_setup(tmp, data_path, NULL);
	ocfg_set_editor(tmp, raw_editor);
	if (ocfg_save(tmp, kConfigFile)) {
		ocfg_free(tmp);
		status_ = "Failed to write ody.conf";
		return false;
	}
	if (ody_store_init(tmp)) {
		ocfg_free(tmp);
		status_ = "Failed to initialize data directory";
		return false;
	}
	ody_store_seed_sample(tmp);
	ody_log_event(tmp, "Install Odyink");
	ocfg_free(tmp);

	if (ody_store_reload(conf_, kConfigFile)) {
		status_ = "Failed to load the new index";
		return false;
	}
	started_ = true;
	if (!was_started)
		need_layout = true;
	has_selection_ = false;
	content_.clear();
	content_error_.clear();
	content_loaded_ = false;
	snprintf(setup_path_, sizeof setup_path_, "%s", data_path);
	snprintf(setup_editor_, sizeof setup_editor_, "%s", ocfg_editor(conf_));
	status_ = "Odyink library installed";
	return true;
}

void ServerGui::draw_setup()
{
	ImGuiViewport *viewport = ImGui::GetMainViewport();
	ImVec2 center(viewport->WorkPos.x + viewport->WorkSize.x * 0.5f
		, viewport->WorkPos.y + viewport->WorkSize.y * 0.5f);

	ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	ImGui::SetNextWindowSize(ImVec2(540.0f, 0.0f), ImGuiCond_Always);
	if (ImGui::Begin("Odyink Server Setup", NULL
		, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize)) {
		ImGui::TextUnformatted("Odyink Server");
		ImGui::Separator();
		ImGui::TextWrapped("Set the data directory for the document library. "
			"The default is ./odydata/.");
		ImGui::Spacing();
		ImGui::InputText("Data path", setup_path_, sizeof setup_path_);
		ImGui::InputTextWithHint("Editor"
			, OSTYPE ? "notepad.exe" : "gedit"
			, setup_editor_, sizeof setup_editor_);
		if (!status_.empty()) {
			ImGui::Spacing();
			ImGui::TextWrapped("%s", status_.c_str());
		}
		ImGui::Spacing();
		if (ImGui::Button("Install"))
			install_server(setup_path_, setup_editor_);
		ImGui::SameLine();
		if (ImGui::Button("Quit"))
			running = false;
	}
	ImGui::End();
	return;
}

void ServerGui::draw_menu()
{
	if (ImGui::BeginMenu("File")) {
		if (ImGui::MenuItem("Import"))
			open_import();
		if (ImGui::MenuItem("Reinstall"))
			open_reinstall();
		ImGui::Separator();
		if (ImGui::MenuItem("Quit"))
			running = false;
		ImGui::EndMenu();
	}
	if (ImGui::BeginMenu("Options")) {
		if (ImGui::MenuItem("About"))
			show_about_ = true;
		ImGui::EndMenu();
	}
	if (ImGui::BeginMenu("View")) {
		if (ImGui::MenuItem("Reset Layout"))
			need_layout = true;
		ImGui::EndMenu();
	}
	return;
}

void ServerGui::draw_documents()
{
	std::vector<Laparc *> docs;
	void *head = ocfg_headptr(conf_);

	ImGui::Begin("Documents");
	ImGui::InputTextWithHint("##search", "Search title"
		, search_, sizeof search_);
	if (ImGui::Button("Import"))
		open_import();
	ImGui::SameLine();
	ImGui::BeginDisabled(!has_selection_);
	if (ImGui::Button("Rename"))
		open_rename();
	ImGui::SameLine();
	if (ImGui::Button("Delete"))
		open_delete();
	ImGui::EndDisabled();
	ImGui::Separator();

	if (head != NULL) {
		if (search_[0] != '\0')
			ody_doc_search(head, search_, collect_doc, &docs);
		else
			ody_doc_visit_all(head, collect_doc, &docs);
	}
	ImGui::TextDisabled("%u document(s)", (unsigned int)docs.size());
	ImGui::BeginChild("##doc_list", ImVec2(0.0f, 0.0f)
		, ImGuiChildFlags_Borders);
	if (docs.empty()) {
		ImGui::TextDisabled("No documents");
	}
	for (Laparc *doc : docs) {
		uint32_t id = lap_get_id(doc);
		std::string label = "[";
		label += lap_get_type(doc);
		label += "] ";
		label += std::to_string(id);
		label += "  ";
		label += lap_get_title(doc);
		if (ImGui::Selectable(label.c_str()
			, has_selection_ && selected_id_ == id))
			select_document(id);
	}
	ImGui::EndChild();
	ImGui::End();
	return;
}

void ServerGui::validate_selection()
{
	if (!has_selection_)
		return;
	if (ocfg_headptr(conf_) == NULL
	 || lap_arc_get(ocfg_headptr(conf_), selected_id_) == NULL) {
		has_selection_ = false;
		content_.clear();
		content_error_.clear();
		content_loaded_ = false;
	}
	return;
}

void ServerGui::select_document(uint32_t id)
{
	if (!has_selection_ || selected_id_ != id) {
		selected_id_ = id;
		has_selection_ = true;
		load_content();
	}
	else {
		load_content();
	}
	return;
}

void ServerGui::load_content()
{
	Laparc *doc;
	const char *type;
	const char *path;

	content_.clear();
	content_error_.clear();
	content_loaded_ = false;
	if (!has_selection_)
		return;
	doc = lap_arc_get(ocfg_headptr(conf_), selected_id_);
	if (doc == NULL) {
		has_selection_ = false;
		return;
	}
	type = lap_get_type(doc);
	path = ody_doc_path(conf_, selected_id_, type);
	if (ody_doc_kind(type) == ODY_DOC_UNKNOWN) {
		content_error_ = "Unsupported document type: ";
		content_error_ += type;
		content_loaded_ = true;
		return;
	}
	if (!odygui::read_text_file(path, content_)) {
		content_error_ = "Cannot read ";
		content_error_ += path;
		content_loaded_ = true;
		return;
	}
	content_loaded_ = true;
	return;
}

void ServerGui::draw_document()
{
	Laparc *doc;
	const char *type;
	OdyDocKind kind;

	ImGui::Begin("Document");
	if (!has_selection_) {
		ImGui::TextDisabled("No document selected");
		ImGui::End();
		return;
	}
	doc = lap_arc_get(ocfg_headptr(conf_), selected_id_);
	if (doc == NULL) {
		ImGui::TextDisabled("No document selected");
		ImGui::End();
		return;
	}
	type = lap_get_type(doc);
	kind = ody_doc_kind(type);

	ImGui::TextUnformatted(lap_get_title(doc));
	ImGui::TextDisabled("ID %u   Type %s", selected_id_, type);
	if (ImGui::Button("Reload"))
		load_content();
	ImGui::SameLine();
	if (ImGui::Button("Edit")) {
		int rc = ody_doc_edit(conf_
			, ody_doc_path(conf_, selected_id_, type));
		status_ = rc == 0 ? "Editor returned" : "Editor failed";
		load_content();
	}
	if (kind == ODY_DOC_EXEC) {
		ImGui::SameLine();
		if (ImGui::Button("Run")) {
			std::string output;
			const char *path = ody_doc_path(conf_, selected_id_, type);
			odygui::run_capture([&]() {
				return ody_doc_exec(path, type);
			}, output);
			run_output_ = output.empty() ? "(no output)" : output;
			show_run_output_ = true;
			status_ = "Executable returned";
		}
	}
	ImGui::Separator();

	if (content_loaded_ && !content_error_.empty()) {
		ImGui::TextWrapped("%s", content_error_.c_str());
	}
	else if (content_loaded_) {
		ImGui::BeginChild("##document_content", ImVec2(0.0f, 0.0f)
			, ImGuiChildFlags_Borders
			, ImGuiWindowFlags_HorizontalScrollbar);
		if (content_.empty())
			ImGui::TextDisabled("(empty file)");
		else
			ImGui::TextUnformatted(content_.c_str());
		ImGui::EndChild();
	}
	else {
		ImGui::TextDisabled("No content loaded");
	}
	ImGui::End();
	return;
}

void ServerGui::draw_log()
{
	double now = ImGui::GetTime();

	if (now >= log_refresh_at_) {
		if (!odygui::read_text_file(ocfg_log(conf_), log_text_))
			log_text_.clear();
		log_refresh_at_ = now + 0.5;
	}
	if (ImGui::Begin("Log")) {
		if (!status_.empty()) {
			ImGui::TextWrapped("%s", status_.c_str());
			ImGui::Separator();
		}
		ImGui::BeginChild("##log", ImVec2(0.0f, 0.0f)
			, ImGuiChildFlags_Borders
			, ImGuiWindowFlags_HorizontalScrollbar);
		if (log_text_.empty())
			ImGui::TextDisabled("No log entries");
		else
			ImGui::TextUnformatted(log_text_.c_str());
		ImGui::EndChild();
	}
	ImGui::End();
	return;
}

void ServerGui::open_import()
{
	pending_drops_.clear();
	import_path_[0] = '\0';
	import_title_[0] = '\0';
	dialog_status_.clear();
	show_import_ = true;
	return;
}

void ServerGui::open_rename()
{
	Laparc *doc = has_selection_
		? lap_arc_get(ocfg_headptr(conf_), selected_id_) : NULL;
	if (doc == NULL)
		return;
	snprintf(rename_title_, sizeof rename_title_, "%s", lap_get_title(doc));
	dialog_status_.clear();
	show_rename_ = true;
	return;
}

void ServerGui::open_delete()
{
	dialog_status_.clear();
	show_delete_ = true;
	return;
}

void ServerGui::open_reinstall()
{
	if (conf_ != NULL && ocfg_data_dir(conf_)[0] != '\0')
		snprintf(setup_path_, sizeof setup_path_, "%s"
			, ocfg_data_dir(conf_));
	if (conf_ != NULL)
		snprintf(setup_editor_, sizeof setup_editor_, "%s"
			, ocfg_editor(conf_));
	dialog_status_.clear();
	show_reinstall_ = true;
	return;
}

void ServerGui::draw_modals()
{
	ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration
		| ImGuiWindowFlags_NoMove
		| ImGuiWindowFlags_NoResize
		| ImGuiWindowFlags_NoSavedSettings
		| ImGuiWindowFlags_NoDocking
		| ImGuiWindowFlags_NoBackground
		| ImGuiWindowFlags_NoInputs
		| ImGuiWindowFlags_NoNav
		| ImGuiWindowFlags_NoFocusOnAppearing
		| ImGuiWindowFlags_NoBringToFrontOnFocus;

	ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
	ImGui::SetNextWindowSize(ImVec2(1.0f, 1.0f));
	ImGui::Begin("##OdyinkServerModalHost", NULL, flags);
	draw_import_modal();
	draw_rename_modal();
	draw_delete_modal();
	draw_reinstall_modal();
	draw_about_modal();
	draw_run_output_modal();
	ImGui::End();
	return;
}

void ServerGui::draw_import_modal()
{
	char normalized[SIZE_BIG + 1];

	if (show_import_) {
		ImGui::OpenPopup("Import Document");
		show_import_ = false;
	}
	ImGui::SetNextWindowSize(ImVec2(560.0f, 0.0f), ImGuiCond_Appearing);
	if (!ImGui::BeginPopupModal("Import Document", NULL
		, ImGuiWindowFlags_AlwaysAutoResize)) {
		pending_drops_.clear();
		return;
	}
	ImGui::TextWrapped("Drag a file onto the Source path field to fill it.");
	ImGui::InputText("Source path", import_path_, sizeof import_path_);
	{
		ImVec2 min = ImGui::GetItemRectMin();
		ImVec2 max = ImGui::GetItemRectMax();

		for (const auto &drop : pending_drops_) {
			if (drop.x < min.x || drop.x > max.x
			 || drop.y < min.y || drop.y > max.y)
				continue;
			if (drop.path.size() > SIZE_BIG) {
				dialog_status_ = "Dropped path is too long";
			}
			else {
				snprintf(import_path_, sizeof import_path_, "%s"
					, drop.path.c_str());
				dialog_status_.clear();
			}
			break;
		}
		pending_drops_.clear();
	}
	ImGui::InputText("Title", import_title_, sizeof import_title_);
	if (!dialog_status_.empty())
		ImGui::TextWrapped("%s", dialog_status_.c_str());
	if (ImGui::Button("Import")) {
		std::string path = normalize_input(import_path_);
		if (path.empty()) {
			dialog_status_ = "Source path is required";
		}
		else if (import_title_[0] == '\0') {
			dialog_status_ = "Title is required";
		}
		else if (path.size() > SIZE_BIG) {
			dialog_status_ = "Source path is too long";
		}
		else {
			strcpy(normalized, path.c_str());
			if (!fexist(normalized)) {
				dialog_status_ = "Source file does not exist";
			}
			else if (ody_doc_import(conf_, normalized
				, import_title_) != 0) {
				dialog_status_ = "Import failed";
			}
			else {
				Laparc *last;
				ody_store_save(conf_);
				last = lap_last_arc(ocfg_headptr(conf_));
				search_[0] = '\0';
				if (last != NULL) {
					selected_id_ = lap_get_id(last);
					has_selection_ = true;
					load_content();
				}
				status_ = "Document imported";
				ImGui::CloseCurrentPopup();
			}
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Cancel"))
		ImGui::CloseCurrentPopup();
	ImGui::EndPopup();
	return;
}

void ServerGui::draw_rename_modal()
{
	if (show_rename_) {
		ImGui::OpenPopup("Rename Document");
		show_rename_ = false;
	}
	if (!ImGui::BeginPopupModal("Rename Document", NULL
		, ImGuiWindowFlags_AlwaysAutoResize))
		return;
	ImGui::InputText("Title", rename_title_, sizeof rename_title_);
	if (!dialog_status_.empty())
		ImGui::TextWrapped("%s", dialog_status_.c_str());
	if (ImGui::Button("Rename")) {
		if (rename_title_[0] == '\0') {
			dialog_status_ = "Title is required";
		}
		else if (ody_doc_rename(conf_, selected_id_, rename_title_) != 0) {
			dialog_status_ = "Rename failed";
		}
		else {
			ody_store_save(conf_);
			status_ = "Document renamed";
			ImGui::CloseCurrentPopup();
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Cancel"))
		ImGui::CloseCurrentPopup();
	ImGui::EndPopup();
	return;
}

void ServerGui::draw_delete_modal()
{
	if (show_delete_) {
		ImGui::OpenPopup("Delete Document");
		show_delete_ = false;
	}
	if (!ImGui::BeginPopupModal("Delete Document", NULL
		, ImGuiWindowFlags_AlwaysAutoResize))
		return;
	ImGui::TextWrapped("Delete document %u?", selected_id_);
	if (ImGui::Button("Delete")) {
		if (ody_doc_remove(conf_, selected_id_) != 0) {
			dialog_status_ = "Delete failed";
		}
		else {
			ody_store_save(conf_);
			has_selection_ = false;
			content_.clear();
			content_error_.clear();
			content_loaded_ = false;
			status_ = "Document deleted";
			ImGui::CloseCurrentPopup();
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Cancel"))
		ImGui::CloseCurrentPopup();
	if (!dialog_status_.empty())
		ImGui::TextWrapped("%s", dialog_status_.c_str());
	ImGui::EndPopup();
	return;
}

void ServerGui::draw_reinstall_modal()
{
	if (show_reinstall_) {
		ImGui::OpenPopup("Reinstall Server");
		show_reinstall_ = false;
	}
	ImGui::SetNextWindowSize(ImVec2(560.0f, 0.0f), ImGuiCond_Appearing);
	if (!ImGui::BeginPopupModal("Reinstall Server", NULL
		, ImGuiWindowFlags_AlwaysAutoResize))
		return;
	ImGui::TextWrapped("Reinstall resets the index and creates the sample "
		"document. Existing document files are not removed.");
	ImGui::InputText("Data path", setup_path_, sizeof setup_path_);
	ImGui::InputTextWithHint("Editor"
		, OSTYPE ? "notepad.exe" : "gedit"
		, setup_editor_, sizeof setup_editor_);
	if (!dialog_status_.empty())
		ImGui::TextWrapped("%s", dialog_status_.c_str());
	if (ImGui::Button("Reinstall")) {
		if (install_server(setup_path_, setup_editor_)) {
			status_ = "Odyink library reinstalled";
			ImGui::CloseCurrentPopup();
		}
		else {
			dialog_status_ = status_;
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Cancel"))
		ImGui::CloseCurrentPopup();
	ImGui::EndPopup();
	return;
}

void ServerGui::draw_about_modal()
{
	if (show_about_) {
		ImGui::OpenPopup("About Odyink Server");
		show_about_ = false;
	}
	if (!ImGui::BeginPopupModal("About Odyink Server", NULL
		, ImGuiWindowFlags_AlwaysAutoResize))
		return;
	ImGui::Text("Odyink Server %s", ODYINK_VERSION);
	ImGui::TextUnformatted("A document manager");
	ImGui::TextUnformatted("Author: smgdream");
	ImGui::Separator();
	ImGui::TextUnformatted("GUI: Dear ImGui docking + SDL3");
	if (ImGui::Button("Close"))
		ImGui::CloseCurrentPopup();
	ImGui::EndPopup();
	return;
}

void ServerGui::draw_run_output_modal()
{
	if (show_run_output_) {
		ImGui::OpenPopup("Execution Output");
		show_run_output_ = false;
	}
	ImGui::SetNextWindowSize(ImVec2(780.0f, 420.0f), ImGuiCond_Appearing);
	if (!ImGui::BeginPopupModal("Execution Output", NULL))
		return;
	ImGui::BeginChild("##run_output"
		, ImVec2(0.0f, -ImGui::GetFrameHeightWithSpacing())
		, ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar);
	ImGui::TextUnformatted(run_output_.c_str());
	ImGui::EndChild();
	if (ImGui::Button("Close"))
		ImGui::CloseCurrentPopup();
	ImGui::EndPopup();
	return;
}


int main(int argc, char **argv)
{
	(void)argc;
	(void)argv;

	odygui::Shell shell;
	ServerGui app;

	if (!shell.init("Odyink Server", ".odyink_server_ui.ini"))
		return 1;
	app.need_layout = !shell.ini_existed();
	if (!app.init()) {
		shell.shutdown();
		return 1;
	}

	while (app.running && shell.begin_frame()) {
		app.handle_dropped_files(shell.take_dropped_files());
		app.draw();
		shell.end_frame();
	}
	app.shutdown();
	shell.shutdown();
	return 0;
}
