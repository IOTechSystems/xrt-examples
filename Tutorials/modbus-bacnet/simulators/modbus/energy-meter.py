# Makes the simulated energy meter behave like a meter on a small load: the voltage,
# current and frequency wander a little, the power follows from them, and the energy
# total counts up. Opening the load relay (the load-relay coil) takes the load off, so
# the current and power fall to 0 and the energy stops counting.
#
# The simulator stores the raw register values: set_value() does not apply the scale of
# the Xrt profile. The voltage 2301 is therefore 230.1 V, as the profile's scale of 0.1 says.
#
# update_values() runs once a second (--delay 1).

import math
import random

POWER_FACTOR = 0.93
SECONDS_PER_HOUR = 3600.0

# Energy that has not yet made a whole 0.01 kWh step in the register
pending_kwh = 0.0
tick = 0


def set_initial(resources):
    resources["demand-period"].set_value(15)  # minutes
    resources["load-relay"].set_value(1)  # closed
    resources["energy-total"].set_value(1250000)  # 12500.00 kWh


def update_values(resources):
    global pending_kwh, tick
    tick += 1

    relay_closed = resources["load-relay"].get_value()

    voltage = 230.0 + 2.0 * math.sin(tick / 40.0) + random.uniform(-0.3, 0.3)
    frequency = 50.0 + 0.05 * math.sin(tick / 25.0) + random.uniform(-0.01, 0.01)
    # The load swings slowly between about 8 A and 16 A
    current = (12.0 + 4.0 * math.sin(tick / 60.0) + random.uniform(-0.1, 0.1)) if relay_closed else 0.0
    power = voltage * current * POWER_FACTOR

    resources["voltage"].set_value(int(round(voltage * 10)))
    resources["current"].set_value(int(round(current * 100)))
    resources["active-power"].set_value(int(round(power)))
    resources["frequency"].set_value(int(round(frequency * 100)))

    # One update is one second of energy: W x s / 3600 = Wh, then / 1000 = kWh
    pending_kwh += power / SECONDS_PER_HOUR / 1000.0
    steps = int(pending_kwh / 0.01)
    if steps > 0:
        pending_kwh -= steps * 0.01
        resources["energy-total"].set_value(resources["energy-total"].get_value() + steps)
