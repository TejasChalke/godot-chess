extends Control
class_name GameManager

const BOARD = preload("uid://dv16bier6dpn8")
@onready var board: Board
const BOARD_SIZE := Vector2(8 * 64, 8 * 64)
var bot: GodotBot

var first_square: int
var second_square: int
var white_to_play: bool
var legal_moves: Array
var bot_mode: bool
var is_bot_white: bool
var is_game_on: bool = false
var game_result: String = ""

var piece_selection_required: bool
var piece_selected: String
var player_move_processed: bool
var current_rotation: float

# Called when the node enters the scene tree for the first time.
func _ready() -> void:
	board = BOARD.instantiate()
	board.square_clicked.connect(_on_square_clicked)
	add_child(board)
	move_child(board, 0)

func setup_board(fen: String, search_time_in_millis: int, bot_mode: bool, is_bot_white: bool):
	board.wipe_board()
	bot = GodotBot.new()
	bot.setup(fen, search_time_in_millis)
	
	var fen_parts: Array = fen.split(" ")
	var row = 7
	var col = 0
	for ch in fen_parts[0]:
		if ch == "/":
			row -= 1
			col = 0
		elif ch.is_valid_int():
			col += ch.to_int()
		elif "kqprbnKQPRBN".contains(ch):
			var piece: int = get_piece(ch)
			board.add_game_piece(piece, row * 8 + col)
			col += 1

	white_to_play = fen_parts.size() < 2 || fen_parts[1] == "w"
	first_square = -1
	second_square = -1
	self.bot_mode = bot_mode
	self.is_bot_white = is_bot_white
	is_game_on = true
	game_result = ""
	
	piece_selection_required = false
	piece_selected = ""
	if is_bot_white:
		current_rotation = 180
		board.set_rotation_override(current_rotation)
	player_move_processed = is_bot_white # player_move_processed allows fetching of the bot move
	update_legal_moves()

func _process(delta: float) -> void:
	if is_game_on && bot_mode && ((is_bot_white && white_to_play) || (!is_bot_white && !white_to_play)):
		if !player_move_processed:
			player_move_processed = true # this will render the player move before starting search for the bot move
		else:
			var bot_move: String = bot.get_bot_move()
			if bot_move == "draw":
				game_result = "Draw"
				is_game_on = false
			elif bot_move == "over":
				game_result = "Black wins" if white_to_play else "White wins"
				is_game_on = false
			else:
				var first_square: int = Board.get_square_from_notation(bot_move.substr(0, 2))
				var second_square: int = Board.get_square_from_notation(bot_move.substr(2, 2))
				var move_piece: int = Board.get_piece_type_from_move(bot_move, white_to_play)
				board.move_piece(white_to_play, first_square, second_square, move_piece)
				
				white_to_play = !white_to_play
				update_legal_moves()
			player_move_processed = false

func _on_square_clicked(index: int, piece: String):
	if !is_game_on:
		return
	if piece_selection_required:
		piece_selected = piece
		
	var is_empty_square = board.squares[index].piece_mask == 0
	var is_white_piece = !is_empty_square && board.is_white_piece(index)
	
	if first_square == -1:
		if !is_empty_square && ((white_to_play && is_white_piece) || (!white_to_play && !is_white_piece)):
			first_square = index
	elif first_square == index:
		first_square = -1 # reset the selection
		board.reset_square()
	else:
		if is_move_valid(index) && (is_empty_square || ((white_to_play && !is_white_piece) || (!white_to_play && is_white_piece))):
			second_square = index
		elif !is_empty_square && ((white_to_play && is_white_piece) || (!white_to_play && !is_white_piece)):
			first_square = index # another piece selected, override the first selection
	
	if first_square != -1 && second_square != -1:
		if !piece_selection_required && Board.is_piece_type(board.squares[first_square].piece_mask, Board.PIECE_PAWN) && ((white_to_play && first_square / 8 == 6) || (!white_to_play && first_square / 8 == 1)):
			piece_selection_required = true
		
		if !piece_selection_required || !piece_selected.is_empty():
			var current_move: String = Board.convert_to_simple_move_notation(first_square, second_square, piece_selected)
			var promotion_piece: int = Board.get_piece_type_from_move(current_move, white_to_play)
			
			board.move_piece(white_to_play, first_square, second_square, promotion_piece)
			board.reset_square()
			
			first_square = -1
			second_square = -1
			white_to_play = !white_to_play
			await get_tree().process_frame
			
			bot.play_move(current_move)
			update_legal_moves()
			
			piece_selection_required = false
			piece_selected = ""
	elif first_square != -1:
		board.highlight_legal_moves(legal_moves.filter(func(legal_move: String): return Board.get_square_from_notation(legal_move.substr(0, 2)) == first_square))

func is_move_valid(index: int) -> bool:
	var current_move: String = Board.convert_to_simple_move_notation(first_square, index, "")
	return legal_moves.filter(func(legal_move: String): return current_move == legal_move.substr(0, 4)).size() > 0

func get_piece(ch: String) -> int:
	return get_piece_mask(ch) | (Board.PIECE_COLOR_BLACK if "kqprbn".contains(ch) else Board.PIECE_COLOR_WHITE)

func get_piece_mask(ch: String) -> int:
	var piece_mask: int = 0
	match ch:
		"k", "K":
			piece_mask = Board.PIECE_KING
		"q", "Q":
			piece_mask = Board.PIECE_QUEEN
		"p", "P":
			piece_mask = Board.PIECE_PAWN
		"r", "R":
			piece_mask = Board.PIECE_ROOK
		"b", "B":
			piece_mask = Board.PIECE_BISHOP
		"n", "N":
			piece_mask = Board.PIECE_KNIGHT
	return piece_mask

func update_legal_moves():
	legal_moves = bot.get_legal_moves()
	if legal_moves.size() == 1:
		if legal_moves[0] == "draw":
			game_result = "Draw"
			is_game_on = false
		elif legal_moves[0] == "over":
			game_result = "Black wins" if white_to_play else "White wins"
			is_game_on = false

func flip_board():
	current_rotation = 180 if current_rotation == 0 else 0
	board.set_rotation_override(current_rotation)
