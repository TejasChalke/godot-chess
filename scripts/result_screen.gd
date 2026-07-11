extends VBoxContainer

@onready var panel: Panel = $".."
@onready var game_manager: GameManager = $"../.."
@onready var result: Label = $Result

func _ready() -> void:
	panel.visible = false

func _process(delta: float) -> void:
	if !game_manager.is_game_on && !game_manager.game_result.is_empty():
		result.text = game_manager.game_result
		panel.visible = true
	else:
		panel.visible = false
