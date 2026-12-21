#include <iostream>
#include <fstream>
#include <string>
#include <expected>
#include <chrono>
#include <thread>


constexpr int kMaxAttempts = 5;
constexpr auto kretryDelay = std::chrono::milliseconds{100};

enum class Error {
    OpenFailed,
    ReadFailed,
};

struct Reading {
    int millidegrees;
    int humidity_millipercent;
};

std::expected<Reading, Error> read_sensor(const std::string& temperature_path, const std::string& humidity_path) {
    std::ifstream temperature_sensor(temperature_path);
    if (!temperature_sensor.is_open()) {
        return std::unexpected(Error::OpenFailed);
    }
    int temperature = 0;
    if(!(temperature_sensor >> temperature)) {
        return std::unexpected(Error::ReadFailed);
    }
    std::ifstream humidity_sensor(humidity_path);
    if (!humidity_sensor.is_open()) {
        return std::unexpected(Error::OpenFailed);
    }
    int humidity = 0;
    if(!(humidity_sensor >> humidity)) {
        return std::unexpected(Error::ReadFailed);
    }
    return Reading{temperature, humidity};
} 


int main() {
    for (int i = 0; i < kMaxAttempts; ++i) {
        auto temp_reading = read_sensor("/sys/bus/iio/devices/iio:device0/in_temp_input", "/sys/bus/iio/devices/iio:device0/in_humidityrelative_input");
        if (temp_reading) {
            std::cout << "Temperature: " << temp_reading->millidegrees << " millidegrees\n";
            std::cout << "Relative Humidity: " << temp_reading->humidity_millipercent << " millipercent\n";
            return 0;
        }
        std::cerr << "Failed to read sensor, retrying...\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(kRetryDelayMs));
    }
    std::cerr << "Failed to read sensor after " << kMaxAttempts << " attempts\n";
    return 1;
}

