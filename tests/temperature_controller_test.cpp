#include "../esp32-spa/inputs/temperature_controller.h"

#include <cassert>
#include <cstring>

using esp32_spa::TemperatureController;

int main() {
  using Status = TemperatureController::Status;

  TemperatureController idle;
  idle.tick(1000, false);
  idle.tick(60000, true);
  assert(idle.request(38, 60000));
  assert(idle.tick(60000, true));

  TemperatureController manual;
  manual.note_manual_press(60000);
  assert(manual.request(38, 60200));
  assert(!manual.tick(60999, true));
  assert(manual.tick(61000, true));

  TemperatureController c;
  assert(!c.request(106, 0));
  assert(c.request(38, 0));
  assert(!c.tick(999, true));
  assert(c.tick(1000, true));
  c.observe(36, 1500);
  assert(!c.tick(1899, false));
  assert(c.tick(1900, false));
  c.observe(37, 2400);
  assert(c.tick(2800, false));
  c.observe(38, 3300);
  assert(!c.tick(3700, false));
  assert(c.status() == Status::REACHED);

  TemperatureController reverse;
  assert(reverse.request(37, 0));
  assert(reverse.tick(5000, true));
  reverse.observe(35, 5500);
  assert(reverse.tick(5900, false));
  reverse.observe(34, 6400);
  assert(!reverse.tick(6800, false));
  assert(!reverse.tick(9000, false));
  assert(!reverse.tick(9499, true));
  assert(reverse.tick(9500, true));
  reverse.observe(34, 10000);
  assert(reverse.tick(10400, false));
  reverse.observe(35, 10900);
  assert(reverse.tick(11300, false));
  reverse.observe(36, 11800);
  assert(reverse.tick(12200, false));
  reverse.observe(37, 12700);
  reverse.tick(13100, false);
  assert(reverse.status() == Status::REACHED);

  TemperatureController timeout;
  assert(timeout.request(37, 0));
  assert(timeout.tick(5000, true));
  timeout.observe(35, 5500);
  assert(timeout.tick(5900, false));
  timeout.observe(35, 6400);
  assert(!timeout.tick(8899, false));
  assert(!timeout.tick(8900, false));
  assert(timeout.status() == Status::FAILED);
  assert(std::strstr(timeout.error(), "feedback"));

  TemperatureController idle_timeout;
  assert(idle_timeout.request(37, 0));
  assert(!idle_timeout.tick(20000, false));
  assert(idle_timeout.status() == Status::FAILED);

  TemperatureController unexpected;
  assert(unexpected.request(37, 0));
  assert(unexpected.tick(5000, true));
  unexpected.observe(35, 5500);
  assert(unexpected.tick(5900, false));
  unexpected.observe(38, 6400);
  assert(unexpected.status() == Status::FAILED);

  TemperatureController interference;
  assert(interference.request(37, 0));
  assert(interference.tick(5000, true));
  interference.observe(35, 5500);
  interference.observe(36, 5600);
  assert(interference.status() == Status::FAILED);

  TemperatureController already_set;
  assert(already_set.request(37, 0));
  assert(already_set.tick(5000, true));
  already_set.observe(37, 5500);
  assert(!already_set.tick(5900, false));
  assert(already_set.status() == Status::REACHED);

  TemperatureController retarget;
  assert(retarget.request(39, 0));
  assert(retarget.tick(5000, true));
  retarget.observe(35, 5500);
  assert(retarget.tick(5900, false));
  assert(retarget.request(34, 6000));
  retarget.observe(36, 6400);
  assert(!retarget.tick(6800, false));
  assert(!retarget.tick(9000, false));
  assert(!retarget.tick(9499, true));
  assert(retarget.tick(9500, true));
  retarget.observe(36, 10000);
  assert(retarget.tick(10400, false));
  retarget.observe(35, 10900);
  assert(retarget.tick(11300, false));
  retarget.observe(34, 11800);
  retarget.tick(12200, false);
  assert(retarget.status() == Status::REACHED);
}
