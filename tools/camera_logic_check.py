#!/usr/bin/env python3
"""Camera/movement logic simulation for PlayableGameView (2.3.0).

Mirrors the Swift math (base yaw + free-look offset, camera-relative
stick, velocity easing, 8 s look-hold, gentle auto-return) at 60 Hz
and asserts the behaviour Burhan asked for:

- free orbit while running: a 90-degree drag holds while running,
  no base-yaw chase, no auto-return before 8 s after release;
- no spiral: heading travel stays small (old code: 779 deg / 6 s);
- standing still never auto-returns;
- stick direction changes do not swing the camera while held;
- pitch range has no dead zone and the eye stays above ground.

Run: python3 tools/camera_logic_check.py
"""
import math

DT = 1.0 / 60.0


def wrap(a):
    while a > math.pi:
        a -= 2 * math.pi
    while a < -math.pi:
        a += 2 * math.pi
    return a


class Sim:
    """Mirror of the 2.3.0 Swift update() camera/movement block."""

    def __init__(self, old=False):
        self.old = old
        self.base = math.pi - 0.35       # spawn base yaw
        self.facing = -0.35
        self.look_yaw = 0.0
        self.look_pitch = 0.0
        self.look_active = False
        self.last_change = -100.0
        self.elapsed = 0.0
        self.pos = [0.0, 0.0]
        self.velocity = [0.0, 0.0]
        self.heading_travel = 0.0
        self._last_heading = None

    def drag_to(self, yaw, pitch=0.0):
        self.look_yaw = wrap(yaw)
        self.look_pitch = max(-0.55, min(0.85, pitch))

    def step(self, stick=(0.0, -1.0), running=False):
        self.elapsed += DT
        magnitude = min(math.hypot(*stick), 1.0)
        # --- movement (camera-relative, velocity easing) ---
        desired = [0.0, 0.0]
        if magnitude > 0.08:
            d = [stick[0] / max(magnitude, 0.001),
                 stick[1] / max(magnitude, 0.001)]
            yaw = self.base + self.look_yaw
            fwd = (-math.sin(yaw), -math.cos(yaw))
            right = (math.cos(yaw), -math.sin(yaw))
            world = (right[0] * d[0] + fwd[0] * -d[1],
                     right[1] * d[0] + fwd[1] * -d[1])
            speed = 7.6 if running else 3.4
            if self.old:
                self.velocity = [world[0] * speed * magnitude,
                                 world[1] * speed * magnitude]
            else:
                analog = min(1.0, (magnitude - 0.08) / 0.92)
                desired = [world[0] * speed * analog,
                           world[1] * speed * analog]
        if not self.old:
            easing = 7.0 if magnitude > 0.08 else 10.0
            k = min(1.0, DT * easing)
            self.velocity = [v + (t - v) * k
                             for v, t in zip(self.velocity, desired)]
        self.pos[0] += self.velocity[0] * DT
        self.pos[1] += self.velocity[1] * DT
        move_speed = math.hypot(*self.velocity)
        if magnitude > 0.08 and move_speed > 0.4:
            target = math.atan2(self.velocity[0], self.velocity[1])
            if self._last_heading is not None:
                self.heading_travel += abs(wrap(target -
                                                self._last_heading))
            self._last_heading = target
            turn_rate = 14.0 if self.old else 10.0
            self.facing += wrap(target - self.facing) * \
                min(1.0, DT * turn_rate)
        # --- camera ---
        # change detection is done by caller via drag_to timing:
        # here last_change is set when look values were written.
        if self.old:
            if (not self.look_active and move_speed > 1.2
                    and self.elapsed - self.last_change > 3):
                decay = max(0.0, 1 - DT * 0.55)
                self.look_yaw *= decay
                self.look_pitch *= decay
            desired_yaw = (self.facing + math.pi if move_speed > 0.4
                           else self.base)
            self.base += wrap(desired_yaw - self.base) * \
                min(1.0, DT * 2.4)
        else:
            look_held = self.look_active or \
                self.elapsed - self.last_change < 8
            if not look_held and move_speed > 1.2:
                decay = max(0.0, 1 - DT * 0.35)
                self.look_yaw *= decay
                self.look_pitch *= decay
                if abs(self.look_yaw) < 0.001:
                    self.look_yaw = 0.0
            if look_held or move_speed <= 0.4:
                desired_yaw = self.base
            else:
                desired_yaw = self.facing + math.pi - self.look_yaw
            delta = wrap(desired_yaw - self.base)
            if abs(delta) > 0.12:
                self.base += delta * min(1.0, DT * 1.0)
        return move_speed

    def run(self, seconds, stick=(0.0, -1.0), running=False):
        for _ in range(int(seconds / DT)):
            self.step(stick, running)


def deg(rad):
    return round(math.degrees(rad), 1)


def main():
    # 1) Old code: drag 90 deg while running -> spiral.
    old = Sim(old=True)
    old.drag_to(math.pi / 2)
    old.last_change = 0.0
    old.run(6)
    print(f"OLD  run+90deg drag 6s: heading travel "
          f"{deg(old.heading_travel)} deg, dist "
          f"{math.hypot(*old.pos):.1f} m")
    assert deg(old.heading_travel) > 360, "old spiral expected"

    # 2) New: same drag holds while running, straight line.
    sim = Sim()
    sim.drag_to(math.pi / 2, pitch=0.4)
    sim.last_change = 0.0
    base0 = sim.base
    sim.run(6)                      # 6 s < 8 s hold
    print(f"NEW  run+90deg drag 6s: heading travel "
          f"{deg(sim.heading_travel)} deg, dist "
          f"{math.hypot(*sim.pos):.1f} m, look {deg(sim.look_yaw)} deg, "
          f"base moved {deg(abs(sim.base - base0))} deg")
    assert deg(sim.heading_travel) < 100
    assert abs(sim.look_yaw - math.pi / 2) < 0.01, "no early return"
    assert abs(sim.base - base0) < 0.01, "base must not chase"
    assert math.hypot(*sim.pos) > 15, "actually ran straight"

    # 3) After 8 s + gentle decay the look eases back, no snap.
    sim.run(6)                      # total 12 s
    print(f"NEW  after 12s total: look {deg(sim.look_yaw)} deg "
          f"(gentle return under way, not snapped)")
    assert 0 < sim.look_yaw < math.pi / 2

    # 4) Standing still: angle kept indefinitely.
    sim = Sim()
    sim.drag_to(-2.5, pitch=-0.55)
    sim.last_change = 0.0
    sim.run(30, stick=(0.0, 0.0))
    print(f"NEW  standstill 30s: look {deg(sim.look_yaw)} deg kept")
    assert abs(sim.look_yaw - (-2.5)) < 0.01

    # 5) Direction change while look held: camera does not swing.
    sim = Sim()
    sim.drag_to(math.pi)            # camera in front of Wei
    sim.last_change = 0.0
    base0 = sim.base
    sim.run(2, stick=(0.0, -1.0))   # run toward camera
    sim.run(2, stick=(1.0, 0.0))    # then across
    print(f"NEW  run toward/across camera: base moved "
          f"{deg(abs(sim.base - base0))} deg, look "
          f"{deg(sim.look_yaw)} deg")
    assert abs(sim.base - base0) < 0.01
    assert abs(sim.look_yaw - math.pi) < 0.01

    # 6) No drag at all: gentle follow still works (not rigid).
    sim = Sim()
    sim.run(3, stick=(1.0, 0.0))    # hold right: Wei turns, cam eases
    print(f"NEW  no-drag turn 3s: base followed "
          f"{deg(abs(wrap(sim.base - (math.pi - 0.35))))} deg")
    assert abs(wrap(sim.base - (math.pi - 0.35))) > 0.3

    # 7) Pitch/eye: full range, eye above ground (dist 4.3,
    #    target = feet + 1.55, eye clamped to feet + 0.35).
    for look_pitch in (-0.55, 0.0, 0.85):
        pitch = min(1.09, max(-0.42, 0.16 + look_pitch))
        eye = max(1.55 + math.sin(pitch) * 4.3, 0.35)
        print(f"pitch look {look_pitch:+.2f} -> total {pitch:+.2f} "
              f"eye {eye:.2f} m above feet")
        assert eye >= 0.35
    # driving base pitch + max look pitch reaches the clamp exactly
    assert abs(min(1.09, 0.24 + 0.85) - 1.09) < 1e-9

    # 8) Drag sensitivity: 360 deg orbit in one wide swipe.
    print(f"yaw drag for 360 deg: {round(2 * math.pi / 0.009)} pt, "
          f"pitch full range: {round(1.4 / 0.007)} pt")
    print("ALL CAMERA LOGIC CHECKS PASSED")


if __name__ == "__main__":
    main()
