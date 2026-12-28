// input.c - reads the controller in port 1.

#include "input.h"

// A real stick never rests at exactly 0, so ignore tiny movements. Worn sticks
// don't reach very far either, so count anything past STICK_MAX as full tilt.
#define STICK_MIN  8.0f
#define STICK_MAX 60.0f

Input input_read(void)
{
  joypad_poll();
  joypad_inputs_t pad      = joypad_get_inputs(JOYPAD_PORT_1);
  joypad_buttons_t pressed = joypad_get_buttons_pressed(JOYPAD_PORT_1);

  Input input = {
    .jump_pressed = pressed.a,
    .jump_held    = pad.btn.a,
    .talk_pressed = pressed.b,
    .camera_turn  = pad.btn.c_right - pad.btn.c_left,
    .camera_tilt  = pad.btn.c_up - pad.btn.c_down,
  };

  // How far the stick is pushed, in any direction.
  float distance = sqrtf(pad.stick_x * pad.stick_x + pad.stick_y * pad.stick_y);
  if (distance > STICK_MIN) {
    float amount = fminf(distance, STICK_MAX) / STICK_MAX;
    input.stick_x = pad.stick_x / distance * amount;
    input.stick_y = pad.stick_y / distance * amount;
  }
  return input;
}
