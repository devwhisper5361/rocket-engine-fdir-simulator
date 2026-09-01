# Rocket Engine FDIR Simulator

A C++20 simulation of a rocket engine sensor, telemetry, control and FDIR chain.

The project simulates redundant **Chamber Pressure Transducers (CPTs)** and **Turbopump Sensors (TPS)** running at different rates. An **Engine Controller** processes the telemetry, performs redundant pressure voting and monitors data validity, while an **FDIR component** detects sensor and controller faults and manages alarms.

Fault injection is used to simulate sensor dropouts and verify the behaviour of the system under degraded conditions.

## Architecture

```text
 ┌──────────────┐
 │  CPT 11      │──┐
 │  CPT 12      │──┼──> Pressure Telemetry ──┐
 │  CPT 13      │──┘                         │
 └──────────────┘                            │
                                            ▼
 ┌──────────────┐                    ┌───────────────┐
 │  TPS 21      │──┐                 │    Engine     │
 │  TPS 22      │──┴─> Pump Telemetry│  Controller   │
 └──────────────┘                    └───────┬───────┘
                                             │
                                             ▼
                                      ┌───────────────┐
                                      │     FDIR      │
                                      │ Fault Monitor │
                                      └───────┬───────┘
                                              │
                                              ▼
                                            Logs
```

Each component executes independently using `std::jthread` and operates at its own periodic rate.

## Components

| Component                  |   Rate | Responsibility                                           |
| -------------------------- | -----: | -------------------------------------------------------- |
| `ChamberPressureSensor` ×3 | 200 Hz | Simulates combustion chamber pressure                    |
| `TurbopumpSensor` ×2       |  25 Hz | Simulates shaft speed, inlet and outlet pressure         |
| `EngineController`         |  50 Hz | Processes telemetry, pressure voting and validity checks |
| `FDIR`                     | 100 Hz | Monitors sensor/controller health and manages alarms     |
| `TelemetryBuffer`          |      — | Thread-safe exchange of sensor telemetry                 |
| `FaultInjectingComponent`  |      — | Injects predefined sensor failures                       |
| `Logger`                   |      — | Thread-safe logging of system events                     |

The simulation runs for a **12-second engine burn**.

## Sensor Simulation

### Chamber Pressure

Three redundant pressure transducers simulate chamber pressure with:

* 0.8 second ignition ramp
* Nominal pressure of approximately 65 bar
* Small 15 Hz pressure oscillation
* Gaussian measurement noise

The three sensors provide redundancy for fault-tolerant pressure estimation.

### Turbopump

Two turbopump sensors provide:

* Shaft speed: approximately 36,000 RPM
* Inlet pressure: approximately 3.5 bar
* Outlet pressure: approximately 95 bar
* Independent measurement noise

## Engine Controller

The controller consumes telemetry from both sensor groups.

For chamber pressure, it takes the newest reading from each available transducer and performs a **median vote**.

For example:

```text
CPT11 = 65.1 bar
CPT12 = 65.3 bar
CPT13 = 82.0 bar

             ↓

Voted pressure = 65.3 bar
```

This allows a single erroneous sensor value to be rejected.

When sensors are lost, the controller degrades gracefully:

```text
3 sensors → median vote
2 sensors → average
1 sensor  → single available value
0 sensors → no valid pressure data
```

Turbopump telemetry is also checked for staleness. Data older than the configured threshold is considered invalid.

## FDIR

FDIR (**Fault Detection, Isolation and Recovery**) monitors the health of the system.

The current implementation focuses on **fault detection and alarm management**.

It detects:

* Sensors that stop producing telemetry
* Invalid controller output

Sensor liveness is monitored using the expected sensor update interval. If a sensor misses the configured number of consecutive intervals, FDIR raises an alarm.

Alarms are latched so that the log records the **transition** rather than repeatedly logging the same fault:

```text
[FDIR] ALARM RAISED!!! CPT11 missed 3 consecutive nominal ticks
[FDIR] ALARM CLEARED CPT11 back to nominal
```

## Multi-Rate Execution

The simulation deliberately uses different execution rates:

```text
Chamber Pressure Sensors    200 Hz
FDIR                        100 Hz
Engine Controller            50 Hz
Turbopump Sensors            25 Hz
```

This models a typical multi-rate embedded system where components cannot assume that every control cycle produces exactly one new sensor sample.

Components use absolute wake-up deadlines:

```cpp
nextWakeUp += m_period;
tick();
std::this_thread::sleep_until(nextWakeUp);
```

This avoids accumulating the execution time of `tick()` into subsequent cycles.

## Telemetry and Thread Safety

Sensor components run concurrently and publish telemetry into bounded `TelemetryBuffer` instances.

The buffer uses:

* `std::deque` for bounded storage
* `std::shared_mutex` for concurrent access
* `std::unique_lock` for writers
* `std::shared_lock` for readers
* A C++20 `HasTimestamp` concept to enforce timestamped telemetry types

This keeps communication between the independently running components thread-safe.

## Fault Injection

Fault scenarios are defined as timed events consisting of:

```text
Start offset + Duration + Fault type
```

`FaultInjectingComponent` controls the fault behaviour at the execution level. During a `Drop` fault window, the component stops publishing telemetry, making the failure appear externally as a sensor that has stopped communicating.

### Available Scenarios

| Command                                | Scenario                          |
| -------------------------------------- | --------------------------------- |
| `./build/src/fsw_sim_exec`             | Nominal operation                 |
| `./build/src/fsw_sim_exec pressure 0`  | CPT sensors fail sequentially     |
| `./build/src/fsw_sim_exec turbopump 0` | Both TPS sensors temporarily fail |
| `./build/src/fsw_sim_exec turbopump 1` | Both TPS sensors fail permanently |

Fault definitions are maintained in:

```text
src/faults/FaultDefinitions.h
```

## Build

Requirements:

* CMake 3.20+
* C++20 compiler
* GCC 13 or Clang 18
* GoogleTest

```bash
cmake -S . -B build
cmake --build build --parallel
```

## Run

Run from the repository root:

```bash
./build/src/fsw_sim_exec
```

Logs are written to:

```text
results/logs/
```

Plots can be generated with:

```bash
python3 results/plots.py
```

## Tests

Unit tests are implemented using GoogleTest.

```bash
cd build
ctest --output-on-failure
```

The tests cover the telemetry buffer and the basic behaviour of the chamber pressure and turbopump sensors.

## Project Structure

```text
src/
├── main.cpp
├── components/
│   ├── Component.*
│   ├── FaultInjectingComponent.*
│   ├── pressure/
│   ├── turbopump/
│   ├── controller/
│   └── fdir/
└── faults/
    └── FaultDefinitions.h

deps/src/
├── TelemetryBuffer.h
├── Logger.h
└── ChronoAliases.h

tests/src/

results/
└── plots.py
```

## Technologies

**C++20 · CMake · Multithreading · `std::jthread` · `std::stop_token` · Thread-safe data structures · C++20 Concepts · GoogleTest · Python**

The project focuses on the **sensor/telemetry/control/FDIR chain** rather than detailed rocket-engine physics.

Current Limitations & Future Improvements

The simulator intentionally uses simplified engine and FDIR models. Possible future improvements include:

FDIR fault isolation
Identify and isolate the sensor responsible for a detected fault.
Turbopump sensor validation
Add consistency checks between the redundant turbopump sensors.
Additional fault types
Support faults such as stuck values, biased measurements, and intermittent failures.
Configurable parameters
Move sensor rates, noise levels, thresholds, and fault timings into a configuration file.
Additional test coverage
Add tests for FDIR fault detection, sensor failures, and controller behaviour.

## License

MIT, see [LICENSE](LICENSE).
