-- Simulates a temperature sensor:
--   Analog Input 0  temperature  (°C, follows a slow sine wave between about 20 and 32 °C)
--   Analog Value 0  high-limit   (°C, writable, default 28.0)
--   Binary Output 0 alarm-output (0 = off, 1 = on, writable)
-- The temperature does not depend on the other two objects: the alarm output only changes when something
-- writes to it.

-- Values are set at priority 16, the lowest BACnet priority, so that writes from Xrt, at a higher priority,
-- take precedence over them
local priority = 16
local lastUpdate = os.time()

-- The temperature updates every 5 seconds, and a full cycle takes 36 updates (3 minutes)
local updateSeconds = 5
local cycleUpdates = 36
local mean = 26.0
local amplitude = 6.0
local step = 0

function Run()
  bacnet.createAnalogInputs(1)
  bacnet.createAnalogValues(1)
  bacnet.createBinaryOutputs(1)

  bacnet.setAnalogInputName(0, "temperature")
  bacnet.setAnalogValueName(0, "high-limit")
  bacnet.setBinaryOutputName(0, "alarm-output")

  bacnet.setAnalogInputPresentValue(0, mean)
  bacnet.setAnalogValuePresentValue(0, 28.0, priority)
  bacnet.setBinaryOutputPresentValue(0, 0, priority)
end

function Update()
  if os.time() - lastUpdate < updateSeconds then
    return
  end
  lastUpdate = os.time()

  step = (step + 1) % cycleUpdates
  local temperature = mean + amplitude * math.sin(2 * math.pi * step / cycleUpdates)
  -- A little noise on top of the wave
  bacnet.setAnalogInputPresentValue(0, temperature + (math.random() - 0.5) * 0.2)
end
