extends Panel

@onready var game_manager: GameManager = $".."
@onready var white_queen_selector: Button = $WhitePieceContainer/Queen/QueenSelector
@onready var white_rook_selector: Button = $WhitePieceContainer/Rook/RookSelector
@onready var white_bishop_selector: Button = $WhitePieceContainer/Bishop/BishopSelector
@onready var white_knight_selector: Button = $WhitePieceContainer/Knight/KnightSelector

func _ready() -> void:
	white_queen_selector.pressed.connect(_on_queen_selected)
	white_rook_selector.pressed.connect(_on_rook_selected)
	white_bishop_selector.pressed.connect(_on_bishop_selected)
	white_knight_selector.pressed.connect(_on_knight_selected)
	remove_theme(white_queen_selector)
	remove_theme(white_rook_selector)
	remove_theme(white_bishop_selector)
	remove_theme(white_knight_selector)
	hide()

func _process(delta: float) -> void:
	if game_manager.piece_selection_required && game_manager.piece_selected.is_empty():
		show()
	else:
		hide()

func _on_queen_selected():
	game_manager._on_square_clicked(game_manager.second_square, "q")
	
func _on_rook_selected():
	game_manager._on_square_clicked(game_manager.second_square, "r")
	
func _on_bishop_selected():
	game_manager._on_square_clicked(game_manager.second_square, "b")
	
func _on_knight_selected():
	game_manager._on_square_clicked(game_manager.second_square, "n")

func remove_theme(button: Button):
	button.flat = true
	button.text = ""
	var new_hover_style = StyleBoxFlat.new()
	new_hover_style.bg_color = Color.ANTIQUE_WHITE
	button.add_theme_stylebox_override("hover", new_hover_style)
