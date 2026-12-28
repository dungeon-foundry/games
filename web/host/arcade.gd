extends Node

# Use the arcade's virtual pad so raw controller events cannot bypass
# its focus, neutral-on-connect and button-release handling.
const ACTIONS = {
	0: "back", 1: "fire", 9: "pause", 10: "confirm",
	12: "north", 13: "south", 14: "west", 15: "east",
}
var host = JavaScriptBridge.get_interface("arcade")
var callback = JavaScriptBridge.create_callback(web_input)
var state := -1
var pause_requested := false
var held := {}
var stick := Vector2.ZERO

func _ready():
	await get_tree().process_frame
	for action in ACTIONS.values():
		InputMap.action_erase_events(action)
	host._webInput = callback
	if not OS.is_userfs_persistent():
		host.warn("Browser storage is unavailable. Progress lasts only until you leave.")

func web_input(args):
	var key := int(args[0])
	var value := float(args[1])
	if key < 0:
		held.clear()
		stick = Vector2.ZERO
		for action in ACTIONS.values():
			Input.action_release(action)
		pause_requested = true
		return
	if key >= 16:
		stick[key - 16] = value
	elif ACTIONS.has(key):
		held[key] = value
		if key < 12:
			update_action(key, value)
			return
	update_action(12, -stick.y)
	update_action(13, stick.y)
	update_action(14, -stick.x)
	update_action(15, stick.x)

func update_action(key, strength):
	strength = maxf(held.get(key, 0), strength)
	if strength > 0:
		Input.action_press(ACTIONS[key], strength)
	else:
		Input.action_release(ACTIONS[key])

func _process(_delta):
	var game = get_tree().current_scene
	# The menu samples the stick once per frame. Keep a complete tap
	# between frames visible for that sample.
	var offers: bool = "offers" in game.run and not game.run.offers.is_empty()
	if game.paused or offers:
		for action in ["west", "east"] if not game.paused else ["north", "south"]:
			if Input.is_action_just_pressed(action) and not Input.is_action_pressed(action):
				Input.action_press(action)
				Input.action_release.call_deferred(action)
	if pause_requested:
		if not game.paused:
			Input.action_press("pause")
			Input.action_release("pause")
		pause_requested = false
	var mode := int(game.paused)
	if "status" in game and game.status != "":
		mode = 2 # Performance trial. Start returns to the menu.
	if offers:
		mode = 4 # Already paused. Disable the host pause button.
	if mode != state:
		state = mode
		host.onFrame(state, false, false)
