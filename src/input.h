#ifndef INPUT_H
#define INPUT_H
typedef enum InputAction {
	Right = (1 << 0),
	Left = (1 << 1),
	Down = (1 << 2),
	Up = (1 << 3),
	Start = (1 << 4),
	Select = (1 << 5),
	Y = (1 << 6),
	B = (1 << 7),
	R = (1 << 8),
	L = (1 << 9),
	X = (1 << 10),
	A = (1 << 11),
} InputAction;
extern InputAction inputs_pressed();
extern InputAction inputs_just_pressed();
extern InputAction inputs_just_released();
extern InputAction inputs_kbd_pressed();
extern void update_inputs();
#endif