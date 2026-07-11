extends Control
class_name Square

signal square_clicked(index: int, piece: String)

var piece_mask: int
var index: int
var color: Color = Color(255, 255, 255)
@export var move_indicator_color: Color
@export var attack_indicator_color: Color
var _show_move_indicator: bool = false
@onready var square_color: ColorRect = $square_color
@onready var highlight: ColorRect = $highlight
@onready var piece: TextureRect = $piece
@onready var click_area: Button = $click_area
var rotation_degrees_override: float


func _ready() -> void:
	custom_minimum_size = Vector2(64, 64)
	size_flags_horizontal = Control.SIZE_EXPAND_FILL
	size_flags_vertical = Control.SIZE_EXPAND_FILL
	
	click_area.flat = true
	click_area.text = ""
	click_area.pressed.connect(_on_pressed)
	click_area.mouse_entered.connect(_on_mouse_entered)
	click_area.mouse_exited.connect(_on_mouse_exited)
	
	square_color.color = color
	apply_texture()

func init(_color: Color, _index: int) -> void:
	color = _color
	index = _index

func _process(_delta: float) -> void:
	if piece:
		piece.pivot_offset = piece.size / 2
		piece.rotation_degrees = rotation_degrees_override

func set_piece(value: int) -> void:
	piece_mask = value

func apply_texture() -> void:
	if piece:
		if piece_mask != 0:
			var image_path = "res://sprites/piece" + str(piece_mask) + ".png"
			piece.texture = load(image_path)
		else:
			piece.texture = null
			
func set_rotation_override(_rotation_degrees_override: float) -> void:
	self.rotation_degrees_override = _rotation_degrees_override

func set_move_indicator(show_move_indicator: bool) -> void:
	_show_move_indicator = show_move_indicator
	highlight.visible = show_move_indicator
	highlight.color = move_indicator_color if piece_mask == 0 else attack_indicator_color

func _on_pressed():
	emit_signal("square_clicked", index, "")

func _on_mouse_entered():
	if _show_move_indicator or piece_mask != 0:
		Input.set_default_cursor_shape(Input.CURSOR_POINTING_HAND)

func _on_mouse_exited():
	Input.set_default_cursor_shape(Input.CURSOR_ARROW)
