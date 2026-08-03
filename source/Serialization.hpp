bool is_file_empty(std::ifstream& file_stream) {
    return file_stream.peek() == std::ifstream::traits_type::eof();
}

// Editor
void save_editor() {
    json editor_ents;
    fox_for (ient, game_state->editor.entities.len()) {
        auto& ent = game_state->editor.entities[ient];
        editor_ents[ient] = ent.to_json();
    }
    game_state->json_game_data.editor["entities"] = editor_ents;

	json editor_boxes;
    fox_for (ibox, game_state->editor.boxes.len()) {
        auto& box = game_state->editor.boxes[ibox];
        editor_boxes[ibox] = box.to_json();
    }
    game_state->json_game_data.editor["boxes"] = editor_boxes;
}

void load_editor() {
    // Load entities
    json& j = game_state->json_game_data.editor["entities"];
	game_state->editor.entities.remove_all();
    for (json::iterator it = j.begin(); it != j.end(); ++it) {
        Component_Visible new_ent;
        new_ent.init_from_json(*it);
        game_state->editor.entities.push(new_ent);
    }

	j = game_state->json_game_data.editor["boxes"];
	game_state->editor.boxes.remove_all();
    for (json::iterator it = j.begin(); it != j.end(); ++it) {
        Edited_Box new_box;
        new_box.from_json(*it);
        game_state->editor.boxes.push(new_box);
    }
}


// Moving all game data to and from disk
void save_game_data_to_disk() {
	// Editor
	save_editor();

	//Write to disk
    save_json_to_disk(game_state->json_game_data.editor, "editor.json");
}

void load_game_data_from_disk() {
	//@todo we really want to be able to disable exception handling altogether
	try {
		std::ifstream editor_stream("editor.json");
		if (!is_file_empty(editor_stream)) {
			game_state->json_game_data.editor << editor_stream;
		}
	} catch (int e) { (void)e; fox_unreachable("JSON exception (editor)"); }

	try {
		std::ifstream mesh_addr_stream("mesh_addrs.json");
		if (!is_file_empty(mesh_addr_stream)) {
			game_state->json_game_data.mesh_addrs << mesh_addr_stream;
		}
	} catch (int e) { (void)e; fox_unreachable("JSON exception (meshAddr)"); }
}
