# Progress log

Newest entries on top. After each session, add what I did, what I learned, and what's next, in my own words.

## Where I am now

- **Current milestone:** Milestone 1, first end-to-end slice (repo, CMake, DHT11 reader class)
- **Next step:**
- **Open questions:**

---

## 2026-12-08: Always-on Pi

**Did:** Moved the Pi next to the router on the main Wi-Fi. Set up Tailscale so I can SSH in from anywhere.
Turned on automatic security updates and the hardware watchdog. Set up the editor over Remote-SSH and gave
the Pi its own GitHub SSH key.

**Learned:**
- NetworkManager profiles and `autoconnect-priority`
- What a VPN mesh does
- What a hardware watchdog is, and why systemd "pets" it

## 2026-11-30: Session 0, first sensor reading

**Did:** Flashed the Pi, SSH with keys, wired the DHT11 to GPIO4, added the `dht11` device tree overlay,
and read temperature from `/sys/bus/iio/devices/iio:device0/in_temp_input`.

**Learned:**
- Device tree: how Linux learns what hardware is attached
- The IIO (Industrial I/O) subsystem and sysfs files
- Fixed-point readings (27000 means 27.000 °C)
- The driver caches readings for about 2 seconds, and the sensor responds slowly to temperature changes

**Decided:** C++23 so I can use `std::expected`. `read()` returns `std::expected<Reading, Error>`.
