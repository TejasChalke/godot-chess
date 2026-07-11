extends VBoxContainer

@onready var game_manager: GameManager = $"../GameManager"
@onready var fen_input: LineEdit = $FenInput
@onready var play_as_white: Button = $PlayAsWhite
@onready var play_as_black: Button = $PlayAsBlack
@onready var bot_simulation: Button = $BotSimulation
@onready var flip_board: Button = $FlipBoard

# Called when the node enters the scene tree for the first time.
func _ready() -> void:
	play_as_white.pressed.connect(_on_play_white)
	play_as_black.pressed.connect(_on_play_black)
	bot_simulation.pressed.connect(_on_bot_sim)
	flip_board.pressed.connect(_on_flip_board)

func _on_play_white():
	var fen_input_text: String = fen_input.text.strip_edges(true, true)
	var fen: String = Board.DEFAULT_FEN if fen_input_text.is_empty() else fen_input_text
	game_manager.setup_board(fen, 2000, true, false)

func _on_play_black():
	var fen_input_text: String = fen_input.text.strip_edges(true, true)
	var fen: String = Board.DEFAULT_FEN if fen_input_text.is_empty() else fen_input_text
	game_manager.setup_board(fen, 2000, true, true)

func _on_bot_sim():
	var fen_input_text: String = fen_input.text.strip_edges(true, true)
	var fen: String = Board.DEFAULT_FEN if fen_input_text.is_empty() else fen_input_text
	game_manager.setup_board(fen, 2000, true, false) # TODO: implement this
	
func _on_flip_board():
	game_manager.flip_board()
