//Implementation of GameShared.hpp

//---Initialization of the Game
//Has to be run before init_game because platform segments need memory and the log from us
//Run on the platform segment
Game_State_Type* init_game_memory_and_log(uint8* memory) {
	Game_State_Type& new_game_state = *(Game_State_Type*)memory;
	new_game_state.log.init();
	uint8* remaining_memory = memory + sizeof(Game_State_Type);

	//Load all game memory into a stack allocator
	auto& heap_stack = new_game_state.heap_stack;
	
	heap_stack = {};
	new(&heap_stack) stack_allocator;
	heap_stack.block_size = memory_size;
	heap_stack.head = (stack_allocator::stack_block*)remaining_memory;
	heap_stack.head->next = nullptr;
	heap_stack.head->size = memory_size;
	heap_stack.tail = heap_stack.head;

	remaining_memory += sizeof(stack_allocator::stack_block); //Leave room for our header
	
	heap_stack.point = remaining_memory;
	heap_stack.head->mem_start = (fuint)heap_stack.point;
	return &new_game_state;
}
