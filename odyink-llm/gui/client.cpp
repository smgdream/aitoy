#include "common.h"
#include "libody.h"

#include <imgui.h>

#include <chrono>
#include <cctype>
#include <cstring>
#include <future>
#include <string>
#include <vector>

namespace {

const char *kConfigFile = "./ody.conf";
const char *kDefaultWebsite = "https://ody.ink/odydata";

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


class ClientGui {
public:
	bool need_layout = true;
	bool running = true;

	bool init();
	void shutdown();
	void draw();

private:
	Odyconf *conf_ = NULL;
	bool started_ = false;
	bool uninstalled_ = false;
	char setup_path_[SIZE_BIG + 1] = "./odydata/";
	char setup_website_[SIZE_BIG + 1] = "https://ody.ink/odydata";
	char setup_editor_[SIZE_BIG + 1] = "";
	char search_[TITLE_MAX_LEN + 1] = "";

	bool has_selection_ = false;
	uint32_t selected_id_ = 0;
	std::string viewer_content_;
	std::string viewer_error_;
	bool viewer_loaded_ = false;

	bool has_downloaded_ = false;
	uint32_t downloaded_id_ = 0;
	std::string downloaded_type_;

	bool index_fetching_ = false;
	std::future<int> index_future_;
	bool doc_fetching_ = false;
	std::future<int> doc_future_;
	uint32_t doc_fetch_id_ = 0;
	std::string doc_fetch_type_;

	bool show_change_website_ = false;
	char website_input_[SIZE_BIG + 1] = "";
	bool show_uninstall_ = false;
	bool show_help_ = false;
	bool show_about_ = false;
	bool show_run_output_ = false;
	std::string dialog_status_;
	std::string status_;
	std::string run_output_;

	void draw_setup();
	void draw_menu();
	void draw_documents();
	void draw_document();
	void draw_site();
	void draw_modals();
	void draw_change_website_modal();
	void draw_uninstall_modal();
	void draw_help_modal();
	void draw_about_modal();
	void draw_run_output_modal();

	void start_index_fetch();
	void start_doc_fetch(uint32_t id, const char *type);
	void poll_fetches();
	void remove_current_cache();
	void clear_viewer();
	void validate_selection();
	void select_document(uint32_t id);
	void load_content();
	bool install_client(const char *raw_path, const char *raw_website
		, const char *raw_editor);
	void open_change_website();
	bool busy() const { return index_fetching_ || doc_fetching_; }
};


bool ClientGui::init()
{
	conf_ = ocfg_create();
	if (conf_ == NULL) {
		status_ = "Out of memory";
		return false;
	}

	if (fexist(kConfigFile)) {
		ocfg_set_path(conf_, kConfigFile);
		ocfg_set_headptr(conf_, NULL);
		started_ = true;
		if (ocfg_website(conf_)[0] == '\0')
			status_ = "Website is not configured";
		else
			start_index_fetch();
		return true;
	}

	started_ = false;
	status_ = "Welcome to Odyink Client";
	return true;
}

void ClientGui::shutdown()
{
	if (index_future_.valid())
		index_future_.wait();
	if (doc_future_.valid())
		doc_future_.wait();

	if (conf_ != NULL) {
		if (started_ && !uninstalled_) {
			remove_current_cache();
			ody_store_unload(conf_);
			ody_cache_clean(conf_);
		}
		else {
			ody_store_unload(conf_);
		}
		ocfg_free(conf_);
		conf_ = NULL;
	}
	started_ = false;
	uninstalled_ = false;
	return;
}

bool ClientGui::install_client(const char *raw_path, const char *raw_website
	, const char *raw_editor)
{
	std::string data_path = normalize_input(raw_path);
	std::string website = normalize_input(raw_website);
	Odyconf *tmp;
	bool was_started = started_;

	if (data_path.empty())
		data_path = "./odydata/";
	if (website.empty())
		website = kDefaultWebsite;
	if (data_path.size() > SIZE_BIG || website.size() > SIZE_BIG) {
		status_ = "Path or website is too long";
		return false;
	}
	if (raw_editor != NULL && strlen(raw_editor) > SIZE_BIG) {
		status_ = "Editor command is too long";
		return false;
	}

	tmp = ocfg_create();
	if (tmp == NULL) {
		status_ = "Out of memory";
		return false;
	}
	ocfg_setup(tmp, data_path.c_str(), website.c_str());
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
	ocfg_free(tmp);

	ocfg_set_path(conf_, kConfigFile);
	ocfg_set_headptr(conf_, NULL);
	started_ = true;
	if (!was_started)
		need_layout = true;
	snprintf(setup_path_, sizeof setup_path_, "%s", data_path.c_str());
	snprintf(setup_website_, sizeof setup_website_, "%s", website.c_str());
	snprintf(setup_editor_, sizeof setup_editor_, "%s", ocfg_editor(conf_));
	status_ = "Odyink Client installed";
	start_index_fetch();
	return true;
}

void ClientGui::draw()
{
	if (!started_) {
		draw_setup();
		return;
	}

	poll_fetches();
	ImGuiID dockspace = odygui::draw_dock_host("OdyinkClientDock"
		, [this]() { draw_menu(); });
	if (need_layout) {
		odygui::build_dock_layout(dockspace, "Documents"
			, "Document", "Site");
		need_layout = false;
	}

	validate_selection();
	draw_documents();
	draw_document();
	draw_site();
	draw_modals();
	return;
}

void ClientGui::draw_setup()
{
	ImGuiViewport *viewport = ImGui::GetMainViewport();
	ImVec2 center(viewport->WorkPos.x + viewport->WorkSize.x * 0.5f
		, viewport->WorkPos.y + viewport->WorkSize.y * 0.5f);

	ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	ImGui::SetNextWindowSize(ImVec2(560.0f, 0.0f), ImGuiCond_Always);
	if (ImGui::Begin("Odyink Client Setup", NULL
		, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize)) {
		ImGui::TextUnformatted("Odyink Client");
		ImGui::Separator();
		ImGui::TextWrapped("Set the cache directory and the website that "
			"provides index.dat and documents.");
		ImGui::Spacing();
		ImGui::InputText("Data path", setup_path_, sizeof setup_path_);
		ImGui::InputText("Website", setup_website_, sizeof setup_website_);
		ImGui::InputTextWithHint("Editor"
			, OSTYPE ? "notepad.exe" : "gedit"
			, setup_editor_, sizeof setup_editor_);
		if (!status_.empty()) {
			ImGui::Spacing();
			ImGui::TextWrapped("%s", status_.c_str());
		}
		ImGui::Spacing();
		if (ImGui::Button("Install"))
			install_client(setup_path_, setup_website_, setup_editor_);
		ImGui::SameLine();
		if (ImGui::Button("Quit"))
			running = false;
	}
	ImGui::End();
	return;
}

void ClientGui::draw_menu()
{
	bool is_busy = busy();

	if (ImGui::BeginMenu("File")) {
		ImGui::BeginDisabled(is_busy);
		if (ImGui::MenuItem("Refresh"))
			start_index_fetch();
		ImGui::EndDisabled();
		ImGui::Separator();
		if (ImGui::MenuItem("Quit"))
			running = false;
		ImGui::EndMenu();
	}
	if (ImGui::BeginMenu("Website")) {
		ImGui::BeginDisabled(is_busy);
		if (ImGui::MenuItem("Change Website"))
			open_change_website();
		if (ImGui::MenuItem("Uninstall")) {
			dialog_status_.clear();
			show_uninstall_ = true;
		}
		ImGui::EndDisabled();
		ImGui::EndMenu();
	}
	if (ImGui::BeginMenu("Help")) {
		if (ImGui::MenuItem("Help"))
			show_help_ = true;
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

void ClientGui::draw_documents()
{
	std::vector<Laparc *> docs;
	void *head = ocfg_headptr(conf_);
	bool is_busy = busy();

	ImGui::Begin("Documents");
	ImGui::InputTextWithHint("##search", "Search title"
		, search_, sizeof search_);
	ImGui::SameLine();
	ImGui::BeginDisabled(is_busy);
	if (ImGui::Button("Refresh"))
		start_index_fetch();
	ImGui::EndDisabled();
	ImGui::Separator();

	if (head != NULL) {
		if (search_[0] != '\0')
			ody_doc_search(head, search_, collect_doc, &docs);
		else
			ody_doc_visit_all(head, collect_doc, &docs);
	}
	if (index_fetching_)
		ImGui::TextDisabled("Fetching index");
	else
		ImGui::TextDisabled("%u document(s)", (unsigned int)docs.size());

	ImGui::BeginDisabled(is_busy);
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
	ImGui::EndDisabled();
	ImGui::End();
	return;
}

void ClientGui::validate_selection()
{
	if (!has_selection_)
		return;
	if (ocfg_headptr(conf_) == NULL
	 || lap_arc_get(ocfg_headptr(conf_), selected_id_) == NULL) {
		remove_current_cache();
		clear_viewer();
		has_selection_ = false;
	}
	return;
}

void ClientGui::clear_viewer()
{
	viewer_content_.clear();
	viewer_error_.clear();
	viewer_loaded_ = false;
	return;
}

void ClientGui::remove_current_cache()
{
	if (!has_downloaded_ || conf_ == NULL)
		return;
	ody_cache_remove_document(conf_, downloaded_id_
		, downloaded_type_.c_str());
	has_downloaded_ = false;
	downloaded_type_.clear();
	return;
}

void ClientGui::start_index_fetch()
{
	std::string site;
	Odyconf *conf = conf_;

	if (!started_ || busy())
		return;
	site = ocfg_website(conf);
	if (site.empty()) {
		status_ = "Website is not configured";
		return;
	}
	index_fetching_ = true;
	status_ = "Fetching index";
	index_future_ = std::async(std::launch::async
		, [conf, site]() {
			return ody_fetch_index(conf, site.c_str());
		});
	return;
}

void ClientGui::start_doc_fetch(uint32_t id, const char *type)
{
	std::string site;
	std::string type_str = type;
	Odyconf *conf = conf_;

	if (busy())
		return;
	site = ocfg_website(conf);
	if (site.empty()) {
		status_ = "Website is not configured";
		return;
	}
	doc_fetching_ = true;
	doc_fetch_id_ = id;
	doc_fetch_type_ = type_str;
	status_ = "Fetching document";
	doc_future_ = std::async(std::launch::async
		, [conf, site, id, type_str]() {
			return ody_fetch_document(conf, site.c_str(), id
				, type_str.c_str());
		});
	return;
}

void ClientGui::poll_fetches()
{
	if (index_fetching_ && index_future_.valid()
	 && index_future_.wait_for(std::chrono::seconds(0))
		== std::future_status::ready) {
		int rc = index_future_.get();
		index_fetching_ = false;
		if (rc == 0) {
			remove_current_cache();
			has_selection_ = false;
			clear_viewer();
			if (ody_store_load(conf_) == 0)
				status_ = "Index updated";
			else
				status_ = "Failed to load index";
		}
		else {
			status_ = "Network error while fetching index";
		}
	}

	if (doc_fetching_ && doc_future_.valid()
	 && doc_future_.wait_for(std::chrono::seconds(0))
		== std::future_status::ready) {
		int rc = doc_future_.get();
		doc_fetching_ = false;
		if (rc == 0) {
			has_downloaded_ = true;
			downloaded_id_ = doc_fetch_id_;
			downloaded_type_ = doc_fetch_type_;
			load_content();
			status_ = "Document loaded";
		}
		else {
			has_selection_ = false;
			clear_viewer();
			status_ = "Network error while fetching document";
		}
	}
	return;
}

void ClientGui::select_document(uint32_t id)
{
	Laparc *doc;
	const char *type;

	if (busy() || !started_)
		return;
	if (has_selection_ && selected_id_ == id)
		return;
	remove_current_cache();
	clear_viewer();
	has_selection_ = true;
	selected_id_ = id;
	doc = lap_arc_get(ocfg_headptr(conf_), id);
	if (doc == NULL) {
		has_selection_ = false;
		return;
	}
	type = lap_get_type(doc);
	if (ody_doc_kind(type) == ODY_DOC_UNKNOWN) {
		viewer_error_ = "Unsupported document type: ";
		viewer_error_ += type;
		viewer_loaded_ = true;
		return;
	}
	start_doc_fetch(id, type);
	return;
}

void ClientGui::load_content()
{
	Laparc *doc;
	const char *type;
	const char *path;

	clear_viewer();
	if (!has_selection_ || ocfg_headptr(conf_) == NULL)
		return;
	doc = lap_arc_get(ocfg_headptr(conf_), selected_id_);
	if (doc == NULL) {
		has_selection_ = false;
		return;
	}
	type = lap_get_type(doc);
	path = ody_doc_path(conf_, selected_id_, type);
	if (!odygui::read_text_file(path, viewer_content_)) {
		viewer_error_ = "Cannot read ";
		viewer_error_ += path;
		viewer_loaded_ = true;
		return;
	}
	viewer_loaded_ = true;
	return;
}

void ClientGui::draw_document()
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
	doc = ocfg_headptr(conf_) != NULL
		? lap_arc_get(ocfg_headptr(conf_), selected_id_) : NULL;
	if (doc == NULL) {
		ImGui::TextDisabled("No document selected");
		ImGui::End();
		return;
	}
	type = lap_get_type(doc);
	kind = ody_doc_kind(type);

	ImGui::TextUnformatted(lap_get_title(doc));
	ImGui::TextDisabled("ID %u   Type %s", selected_id_, type);
	if (doc_fetching_) {
		ImGui::TextDisabled("Fetching document");
		ImGui::End();
		return;
	}
	if (kind == ODY_DOC_EXEC && has_downloaded_
	 && downloaded_id_ == selected_id_) {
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
		ImGui::Separator();
	}
	else if (kind == ODY_DOC_EXEC) {
		ImGui::TextDisabled("Download the document before running it");
		ImGui::Separator();
	}

	if (viewer_loaded_ && !viewer_error_.empty()) {
		ImGui::TextWrapped("%s", viewer_error_.c_str());
	}
	else if (viewer_loaded_) {
		ImGui::BeginChild("##document_content", ImVec2(0.0f, 0.0f)
			, ImGuiChildFlags_Borders
			, ImGuiWindowFlags_HorizontalScrollbar);
		if (viewer_content_.empty())
			ImGui::TextDisabled("(empty file)");
		else
			ImGui::TextUnformatted(viewer_content_.c_str());
		ImGui::EndChild();
	}
	else {
		ImGui::TextDisabled("No content loaded");
	}
	ImGui::End();
	return;
}

void ClientGui::draw_site()
{
	bool is_busy = busy();

	ImGui::Begin("Site");
	ImGui::TextUnformatted("Website");
	ImGui::SameLine();
	ImGui::TextDisabled("%s", ocfg_website(conf_)[0] != '\0'
		? ocfg_website(conf_) : "(not configured)");
	ImGui::TextUnformatted("Data");
	ImGui::SameLine();
	ImGui::TextDisabled("%s", ocfg_data_dir(conf_));
	if (!status_.empty()) {
		ImGui::Separator();
		ImGui::TextWrapped("%s", status_.c_str());
	}
	ImGui::Separator();
	ImGui::BeginDisabled(is_busy);
	if (ImGui::Button("Refresh"))
		start_index_fetch();
	ImGui::SameLine();
	if (ImGui::Button("Change Website"))
		open_change_website();
	ImGui::SameLine();
	if (ImGui::Button("Uninstall")) {
		dialog_status_.clear();
		show_uninstall_ = true;
	}
	ImGui::EndDisabled();
	ImGui::End();
	return;
}

void ClientGui::open_change_website()
{
	std::string site = ocfg_website(conf_);
	if (site.empty())
		site = kDefaultWebsite;
	snprintf(website_input_, sizeof website_input_, "%s", site.c_str());
	dialog_status_.clear();
	show_change_website_ = true;
	return;
}

void ClientGui::draw_modals()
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
	ImGui::Begin("##OdyinkClientModalHost", NULL, flags);
	draw_change_website_modal();
	draw_uninstall_modal();
	draw_help_modal();
	draw_about_modal();
	draw_run_output_modal();
	ImGui::End();
	return;
}

void ClientGui::draw_change_website_modal()
{
	if (show_change_website_) {
		ImGui::OpenPopup("Change Website");
		show_change_website_ = false;
	}
	ImGui::SetNextWindowSize(ImVec2(560.0f, 0.0f), ImGuiCond_Appearing);
	if (!ImGui::BeginPopupModal("Change Website", NULL
		, ImGuiWindowFlags_AlwaysAutoResize))
		return;
	ImGui::TextWrapped("The current index will be replaced with index.dat from "
		"the new website.");
	ImGui::InputText("Website", website_input_, sizeof website_input_);
	if (!dialog_status_.empty())
		ImGui::TextWrapped("%s", dialog_status_.c_str());
	if (ImGui::Button("Change")) {
		int rc = ody_change_website(conf_, website_input_, kConfigFile);
		if (rc == 0) {
			remove_current_cache();
			has_selection_ = false;
			clear_viewer();
			status_ = "Website updated";
			ImGui::CloseCurrentPopup();
		}
		else if (rc == 1) {
			dialog_status_ = "Network error";
		}
		else {
			dialog_status_ = "Website update failed";
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Cancel"))
		ImGui::CloseCurrentPopup();
	ImGui::EndPopup();
	return;
}

void ClientGui::draw_uninstall_modal()
{
	if (show_uninstall_) {
		ImGui::OpenPopup("Uninstall Odyink Client");
		show_uninstall_ = false;
	}
	if (!ImGui::BeginPopupModal("Uninstall Odyink Client", NULL
		, ImGuiWindowFlags_AlwaysAutoResize))
		return;
	ImGui::TextWrapped("Remove the cached documents, index and ody.conf?");
	if (ImGui::Button("Uninstall")) {
		ody_uninstall(conf_, kConfigFile);
		uninstalled_ = true;
		status_ = "Odyink Client uninstalled";
		running = false;
		ImGui::CloseCurrentPopup();
	}
	ImGui::SameLine();
	if (ImGui::Button("Cancel"))
		ImGui::CloseCurrentPopup();
	ImGui::EndPopup();
	return;
}

void ClientGui::draw_help_modal()
{
	if (show_help_) {
		ImGui::OpenPopup("Help");
		show_help_ = false;
	}
	if (!ImGui::BeginPopupModal("Help", NULL
		, ImGuiWindowFlags_AlwaysAutoResize))
		return;
	ImGui::TextWrapped("Refresh downloads index.dat from the configured "
		"website. Selecting a document downloads it on demand. "
		"Downloads run in the background so the interface stays responsive.");
	ImGui::TextWrapped("Use Website > Change Website to switch servers. "
		"Uninstall removes the cache and ody.conf.");
	if (ImGui::Button("Close"))
		ImGui::CloseCurrentPopup();
	ImGui::EndPopup();
	return;
}

void ClientGui::draw_about_modal()
{
	if (show_about_) {
		ImGui::OpenPopup("About Odyink Client");
		show_about_ = false;
	}
	if (!ImGui::BeginPopupModal("About Odyink Client", NULL
		, ImGuiWindowFlags_AlwaysAutoResize))
		return;
	ImGui::Text("Odyink Client %s", ODYINK_VERSION);
	ImGui::TextUnformatted("A document reader");
	ImGui::TextUnformatted("Author: smgdream");
	ImGui::Separator();
	ImGui::TextUnformatted("GUI: Dear ImGui docking + SDL3");
	if (ImGui::Button("Close"))
		ImGui::CloseCurrentPopup();
	ImGui::EndPopup();
	return;
}

void ClientGui::draw_run_output_modal()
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
	ClientGui app;

	if (!shell.init("Odyink Client", ".odyink_client_ui.ini"))
		return 1;
	app.need_layout = !shell.ini_existed();
	if (!app.init()) {
		shell.shutdown();
		return 1;
	}

	while (app.running && shell.begin_frame()) {
		(void)shell.take_dropped_files();
		app.draw();
		shell.end_frame();
	}
	app.shutdown();
	shell.shutdown();
	return 0;
}
