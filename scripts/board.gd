extends VBoxContainer
class_name Board

const SQUARE = preload("uid://l7d5v2uu4rgs")
var squares: Array[Square]
var delayed_rotation_pending: bool

@export var color_dark: Color
@export var color_light: Color

const PIECE_COLOR_WHITE = 8
const PIECE_COLOR_BLACK = 16

const PIECE_KING = 1
const PIECE_QUEEN = 2
const PIECE_PAWN = 3
const PIECE_ROOK = 4
const PIECE_BISHOP = 5
const PIECE_KNIGHT = 6

const row_start: int = ord("1")
const col_start: int = ord("a")
const DEFAULT_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0"

var rotation_degrees_override: float

signal square_clicked(index: int)

# Called when the node enters the scene tree for the first time.
func _ready() -> void:
	add_theme_constant_override("separation", 0)
	squares = []
	wipe_board()
	
func _process(_delta: float) -> void:
	rotation_degrees = rotation_degrees_override

func _on_square_clicked(index: int, piece: String):
	emit_signal("square_clicked", index, piece)

func add_game_piece(piece_mask: int, square_index: int) -> void:
	var square = squares[square_index]
	square.set_piece(piece_mask)
	square.apply_texture()

func move_piece(white_to_play: bool, start_square: int, target_square: int, promotion_piece: int):
	var piece_to_place = squares[start_square].piece_mask if promotion_piece == -1 else promotion_piece
	
	if is_piece_type(squares[start_square].piece_mask, PIECE_PAWN) && (start_square - target_square) % 8 != 0 && squares[target_square].piece_mask == 0:
		# it is an en passant capture
		var ep_square = target_square - (8 if white_to_play else -8)
		squares[ep_square].piece_mask = 0
		squares[ep_square].apply_texture()
		
	if is_piece_type(squares[start_square].piece_mask, PIECE_KING) && abs(start_square - target_square) == 2:
		if start_square < target_square:
			# king side castling
			squares[target_square - 1].piece_mask = squares[target_square + 1].piece_mask
			squares[target_square + 1].piece_mask = 0
			squares[target_square - 1].apply_texture()
			squares[target_square + 1].apply_texture()
		else:
			# queen side castling
			squares[target_square + 1].piece_mask = squares[target_square - 2].piece_mask
			squares[target_square - 2].piece_mask = 0
			squares[target_square + 1].apply_texture()
			squares[target_square - 2].apply_texture()
	
	squares[target_square].piece_mask = piece_to_place
	squares[target_square].apply_texture()
	squares[start_square].piece_mask = 0
	squares[start_square].apply_texture()

func is_white_piece(index: int) -> bool:
	return (squares[index].piece_mask & PIECE_COLOR_WHITE) != 0

static func convert_to_simple_move_notation(first_square: int, second_square: int, promotion_type: String):
	var notation: String = char(col_start + first_square % 8) + char(row_start + first_square / 8)
	notation += char(col_start + second_square % 8) + char(row_start + second_square / 8)
	return notation + promotion_type

static func get_square_from_notation(notation: String) -> int:
	return ord(notation[0]) - col_start + (ord(notation[1]) - row_start) * 8

func wipe_board():
	for square in squares:
		square.queue_free()
		
	squares.clear()
	squares.resize(64)
	rotation_degrees = 0
	for row in range(7, -1, -1):
		var square_row: HBoxContainer = HBoxContainer.new()
		square_row.add_theme_constant_override("separation", 0)
		add_child(square_row)
		
		for col in range(8):
			var current_square: Square = SQUARE.instantiate()
			current_square.init(color_dark if row % 2 == col % 2 else color_light, row * 8 + col)
			current_square.square_clicked.connect(_on_square_clicked)
			
			square_row.add_child(current_square)
			squares[row * 8 + col] = current_square
		
func reset_square():
	for square in squares:
		square.set_move_indicator(false)

func highlight_legal_moves(legal_moves: Array):
	reset_square()
		
	for move in legal_moves:
		var target_square: int = get_square_from_notation(move.substr(2, 2))
		squares[target_square].set_move_indicator(true)
		
func set_rotation_override(_rotation_degrees_override: float) -> void:
	self.pivot_offset = size / 2
	self.rotation_degrees_override = _rotation_degrees_override
	for square in squares:
		square.set_rotation_override(rotation_degrees_override)
	
static func get_piece_type_from_move(move: String, white_to_play: bool) -> int:
	if move.length() == 4:
		return -1
	
	var piece_mask = -1
	match move[4]:
		"q":
			piece_mask = PIECE_QUEEN
		"r":
			piece_mask = PIECE_ROOK
		"b":
			piece_mask = PIECE_BISHOP
		"n":
			piece_mask = PIECE_KNIGHT
	return piece_mask | (PIECE_COLOR_WHITE if white_to_play else PIECE_COLOR_BLACK)
	
static func is_piece_type(piece: int, piece_mask: int) -> bool:
	return (piece & piece_mask) == piece_mask
