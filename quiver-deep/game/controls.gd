extends RefCounted

static func setup():
	bind("west", [KEY_LEFT, KEY_A], JOY_BUTTON_DPAD_LEFT, JOY_AXIS_LEFT_X, -1)
	bind("east", [KEY_RIGHT, KEY_D], JOY_BUTTON_DPAD_RIGHT, JOY_AXIS_LEFT_X, 1)
	bind("north", [KEY_UP, KEY_W], JOY_BUTTON_DPAD_UP, JOY_AXIS_LEFT_Y, -1)
	bind("south", [KEY_DOWN, KEY_S], JOY_BUTTON_DPAD_DOWN, JOY_AXIS_LEFT_Y, 1)
	InputMap.add_action("confirm")
	bind("fire", [KEY_C], JOY_BUTTON_B)
	bind("pause", [KEY_ENTER, KEY_KP_ENTER, KEY_ESCAPE], JOY_BUTTON_START)
	if not OS.has_feature("web"):
		# Distinguish the launcher's Start from Escape and the other pause inputs.
		bind("port_start", [KEY_ENTER])
		bind("guide", [KEY_F8])
	bind("back", [KEY_Z], JOY_BUTTON_A)
	var click := InputEventMouseButton.new()
	click.button_index = MOUSE_BUTTON_LEFT
	InputMap.action_add_event("fire", click)

static func bind(action, keys, button = null, axis = null, value = 0):
	InputMap.add_action(action, 0.3)
	for code in keys:
		var key := InputEventKey.new()
		key.keycode = code
		InputMap.action_add_event(action, key)
	if button == null:
		return
	var pad := InputEventJoypadButton.new()
	pad.device = -1
	pad.button_index = button
	InputMap.action_add_event(action, pad)
	if axis != null:
		var stick := InputEventJoypadMotion.new()
		stick.device = -1
		stick.axis = axis
		stick.axis_value = value
		InputMap.action_add_event(action, stick)
