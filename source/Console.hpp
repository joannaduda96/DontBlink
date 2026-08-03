// @todo ImGui currently defaults to malloc for allocation. Change this to use FoxLib allocators
// @todo cleanup, maybe foxlib generic write when that gets done
// @rename our naming conventions instead of imgui's
struct Console {
	char                  InputBuf[256];
    ImVector<char*>       Items;
    bool                  ScrollToBottom;
    ImVector<char*>       History;
    int                   HistoryPos;    // -1: new line, 0..History.Size-1 browsing history.
    ImVector<const char*> Commands;

	void init();
	void ClearLog();
	void AddLog(const char* fmt, ...) IM_FMTARGS(2);
	void Draw(const char* title, bool* p_open);
	void ExecCommand(const char* command_line);
	static int TextEditCallbackStub(ImGuiTextEditCallbackData* data);
	int TextEditCallback(ImGuiTextEditCallbackData* data);
};

