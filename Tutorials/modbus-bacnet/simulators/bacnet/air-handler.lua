-- Makes the simulated air handling unit behave like one: the supply air temperature
-- follows the fan, the fan status follows the fan command, and the fan speed moves
-- towards the setpoint.
--
-- BACnet object instances are counted from 0 for each object type, so the six objects
-- below are analog input 0 to 2, analog output 0, binary input 0 and binary output 0.
-- The device profile in deployment/bacnet_ip/profiles must use the same numbers.

local ready = false

-- The fan speed moves this many percent a second towards the setpoint
local FAN_RAMP = 5

local fan_speed = 0
local seconds = 0

function Run ()
  bacnet.createAnalogInputs (3)
  bacnet.createAnalogOutputs (1)
  bacnet.createBinaryInputs (1)
  bacnet.createBinaryOutputs (1)

  bacnet.setAnalogInputName (0, "Supply Air Temperature")
  bacnet.setAnalogInputName (1, "Return Air Temperature")
  bacnet.setAnalogInputName (2, "Fan Speed")
  bacnet.setAnalogOutputName (0, "Fan Speed Setpoint")
  bacnet.setBinaryInputName (0, "Fan Status")
  bacnet.setBinaryOutputName (0, "Fan Command")

  bacnet.setAnalogInputUnits (0, "degrees-celsius")
  bacnet.setAnalogInputUnits (1, "degrees-celsius")
  bacnet.setAnalogInputUnits (2, "percent")
  bacnet.setAnalogOutputUnits (0, "percent")

  -- The fan starts on, with the setpoint at 50 %
  bacnet.setAnalogOutputPresentValue (0, 50, 16)
  bacnet.setBinaryOutputPresentValue (0, 1, 16)
  ready = true

  while isBacnetRunning () do
    seconds = seconds + 1

    local running = bacnet.getBinaryOutputPresentValue (0) == 1
    local setpoint = bacnet.getAnalogOutputPresentValue (0)

    -- Step the fan speed towards the setpoint, or towards 0 when the fan is off
    local target = running and setpoint or 0
    if fan_speed < target then
      fan_speed = math.min (fan_speed + FAN_RAMP, target)
    elseif fan_speed > target then
      fan_speed = math.max (fan_speed - FAN_RAMP, target)
    end

    local return_air = 22.0 + 0.5 * math.sin (seconds / 90)
    -- The supply air is 14 degrees at full fan speed, and warms by up to 4 degrees as the
    -- fan slows down, so a change of the fan speed shows in the supply air temperature
    local supply_air = 14.0 + (return_air - 14.0) * (1 - fan_speed / 100) * 0.5
    supply_air = supply_air + 0.2 * math.sin (seconds / 17)

    bacnet.setAnalogInputPresentValue (0, supply_air)
    bacnet.setAnalogInputPresentValue (1, return_air)
    bacnet.setAnalogInputPresentValue (2, fan_speed)
    bacnet.setBinaryInputPresentValue (0, fan_speed > 0 and 1 or 0)

    bacnet.sleep (1)
  end
end

function Update ()
  -- Nothing to do on every cycle: Run () does all the work, once a second
end
