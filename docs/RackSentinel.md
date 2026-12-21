# RackSentinel

*Working name. Rename it if you like.*

An open-source **rack monitoring gateway** written in modern C++. It runs on a Raspberry Pi 4, polls power equipment and environmental sensors, serves that data through industry-standard protocols (SNMP, Modbus TCP, REST, Prometheus), and raises alarms when something goes wrong.

It's a small, from-scratch take on the job a data-center network management card does: sitting between a UPS and the people and systems watching it.

---

## Why this project

- **Career target:** C++ embedded and firmware work on data-center monitoring products (Vertiv RDU120 team). The project should show the skills that team uses daily.
- **Resume gaps it fills:** backs up the C/C++ skill claim, adds systems depth (protocols, concurrency, embedded Linux, security), and is fully solo and fully defensible.
- **Real users:** homelab and small server-closet owners who want to monitor a UPS or rack without enterprise software.

## Goals

- Poll a simulated UPS (an **ESP32**) over **Modbus RTU** (direct UART first, RS-485 later) and **Modbus TCP**, and read a real **DHT11 temperature/humidity sensor** through the Linux kernel driver.
- Serve the same live data through **SNMP (v2c + v3)**, a **Modbus TCP server**, a **REST API**, and a **Prometheus `/metrics`** endpoint.
- Run a configurable **alarm engine** (thresholds, hysteresis/debounce, email + webhook notifications).
- Make it **secure by default**: HTTPS, authenticated API, SNMPv3, no default passwords.
- Handle unreliable hardware gracefully: the DHT11 fails reads regularly, so use retries, staleness flags, and a "sensor offline" alarm.
- Run reliably on a **Raspberry Pi 4 (1GB)** as a systemd service with low CPU and memory use.

## Non-goals

- Copying, reverse-engineering, or mirroring any Vertiv firmware, internal design, or confidential material. Build only from **public specs and open protocols**.
- BACnet (maybe a stretch goal), a full web UI, multi-device fleet management.
- Secure boot or hardware trust anchors. Mention them in the design doc as "what production hardware would add."

---

## Architecture

```
                 ┌──────────────────────── RackSentinel (C++ daemon) ────────────────────────┐
                 │                                                                            │
  ESP32 fake UPS ┼─► Modbus RTU/TCP ─┐                                  ┌─► SNMP agent (AgentX) ─┼─► NMS / snmpwalk
  (UART / RS-485)│      poller       │                                  │                         │
                 │                   ├─► Data model ─► Alarm engine ───┼─► Modbus TCP server ────┼─► BMS / SCADA
  DHT11 (GPIO4) ─┼─► IIO sysfs ──────┘   (thread-safe      │            │                         │
  (kernel driver)│      reader            snapshot store)   │            ├─► REST API (HTTPS) ─────┼─► scripts / tools
                 │                                          │            │                         │
                 │                                          ▼            └─► Prometheus /metrics ──┼─► Grafana
                 │                               Notifications                                      │
                 │                               (email, webhook)                                   │
                 └────────────────────────────────────────────────────────────────────────────────────┘
```

### Components

| Component | Responsibility | Key design points |
|---|---|---|
| **Pollers** | Read device registers and sensors on a schedule | One thread per source, timeouts + retries, CRC checks on Modbus RTU frames; DHT11 read via `/sys/bus/iio/devices/iio:device0/` at most every ~2s, with retries on EIO |
| **Data model** | Single source of truth for the latest readings + device status | Thread-safe snapshot store (readers never block the pollers), timestamps + staleness flags |
| **Alarm engine** | Evaluate rules against new readings | Thresholds with hysteresis, debounce windows, alarm states (active / acknowledged / cleared) |
| **Notifiers** | Deliver alarm events | Async queue so slow SMTP never blocks polling, retry with backoff |
| **Protocol frontends** | Expose the data model | SNMP subagent (net-snmp AgentX), Modbus TCP server, REST (HTTPS), Prometheus text format |
| **Config** | Devices, register maps, alarm rules, credentials | YAML or TOML file, validated at startup, hot reload on SIGHUP |

### The device simulator

Firmware on the **ESP32** (from the SunFounder kit) that pretends to be a UPS: battery charge, input/output voltage, load %, runtime, on-battery flag. It answers Modbus RTU requests over a direct UART link to the Pi (Pi pins 8/10 to ESP32 RX/TX, plus ground; both are 3.3V logic), with RS-485 transceivers as a later upgrade. Kit parts **inject faults physically**: a button simulates power loss, the tilt switch or PIR sensor stands in for a door-closure input, and the firmware can also send timeouts or corrupt frames on command. A laptop-side Modbus TCP simulator is still useful for CI and development away from the hardware.

---

## Tech stack

- **Language:** C++20
- **Build:** CMake, with Conan or vcpkg for dependencies
- **Libraries (tentative):** libmodbus, net-snmp (AgentX), an HTTP server (cpp-httplib or Boost.Beast), OpenSSL, spdlog, a YAML/TOML parser
- **Testing:** GoogleTest, libFuzzer on the Modbus frame parser, sanitizers (ASan/UBSan/TSan) in CI
- **CI:** GitHub Actions: build, clang-tidy, tests, sanitizers, coverage report, ARM64 cross-compile
- **Target:** Raspberry Pi 4 (1GB), Raspberry Pi OS Lite 64-bit, deployed as a systemd service
- **Simulator firmware:** ESP32 (Arduino or ESP-IDF)

---

## Milestones

### Session 0: setup
- [ ] Flash Raspberry Pi OS Lite (64-bit) with Imager: hostname, user, Wi-Fi, SSH enabled
- [ ] `ssh` in, update, install `build-essential cmake git gdb`; set up VS Code Remote-SSH
- [ ] Wire the DHT11 with the Pi off: VCC → pin 1 (3.3V), GND → pin 6, DATA → pin 7 (GPIO4)
- [ ] Add `dtoverlay=dht11,gpiopin=4` to `/boot/firmware/config.txt`, reboot, and `cat` a reading from `/sys/bus/iio/devices/iio:device0/in_temp_input`

### Milestone 1: first end-to-end slice
- [ ] Repo, CMake, GoogleTest, GitHub Actions CI with ASan/TSan
- [ ] DHT11 reader class with retries and staleness tracking
- [ ] Poller thread + thread-safe snapshot store
- [ ] REST endpoint returning live readings as JSON; tag `v0.1`

### Milestone 2: alarms + observability
- [ ] Alarm engine: thresholds, hysteresis, debounce, "sensor offline" alarm
- [ ] Email/webhook notifier on an async queue
- [ ] Prometheus `/metrics` + a Grafana dashboard
- [ ] systemd service with `Restart=on-failure`

### Milestone 3: ESP32 fake UPS + protocols
- [ ] ESP32 firmware answering Modbus RTU over UART; button-triggered power-loss fault
- [ ] Modbus RTU poller on the Pi (CRC, timeouts, retries); fuzz the frame parser
- [ ] SNMP subagent with a small custom MIB; verify with `snmpwalk`
- [ ] Modbus TCP server frontend

### Milestone 4: security + proof
- [ ] HTTPS, API authentication, SNMPv3, no default credentials
- [ ] Benchmarks: poll-to-alarm latency, CPU and RSS memory on the Pi, multi-day uptime run
- [ ] README with wiring photo, design doc (`docs/decisions.md`), demo GIF
- [ ] Post to r/homelab for real users
- [ ] Stretch: RS-485 transceivers on the UART link; BACnet

---

## Hardware

**Have:** Raspberry Pi 4 Model B (1GB), official 15W USB-C power supply, 32GB microSD, DHT11 module + ESP32 + buttons/sensors (SunFounder ESP32 Starter Kit), jumper wires.

**Later (optional):** RS-485 transceiver modules or 2× USB-to-RS485 adapters (~$11 each) to make the Pi ↔ ESP32 link a real RS-485 bus.

---

## Metrics to collect (for the resume)

- DHT11 read success rate (successful reads / attempts)
- Poll-to-alarm latency (p50 / p99)
- Max sustained poll rate per device
- CPU % and resident memory on the Pi under load
- Test count, coverage %, fuzzing hours or executions with zero crashes
- Real users or GitHub stars after the homelab post

## Interview talking points to prepare

- Why read the DHT11 through the kernel IIO driver instead of bit-banging it from user space
- Why a snapshot store instead of a single mutex around everything
- How hysteresis and debounce prevent alarm storms
- How the notifier queue isolates slow I/O from polling
- What SNMPv3 adds over v2c, and the HTTPS/auth threat model
- What the fuzzer found, and what changes for 100+ devices

---

## Open questions

- [ ] Ask the old manager or a teammate: Linux or RTOS? C++17 or 20? Which protocols does the team own?
- [ ] Is BACnet worth adding as a stretch goal?
- [ ] Final project name
