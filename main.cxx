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

class Dht11Reader {
public:
    Dht11Reader(const std::string& temperature_path, const std::string& humidity_path)
        : temperature_path_{temperature_path}
        , humidity_path_{humidity_path} {}

    std::expected<Reading, Error> read() const;

private:
    std::string temperature_path_;
    std::string humidity_path_;
};

std::expected<Reading, Error> Dht11Reader::read() const {
    for (int attempt = 0; attempt < kMaxAttempts; ++attempt) {
        std::ifstream temperature_sensor(temperature_path_);
        if (!temperature_sensor.is_open()) {
            return std::unexpected(Error::OpenFailed);
        }
        int temperature = 0;
        if (!(temperature_sensor >> temperature)) {
            if (attempt + 1 < kMaxAttempts) {
                std::this_thread::sleep_for(kretryDelay);
                continue;
            }
            break;
        }

        std::ifstream humidity_sensor(humidity_path_);
        if (!humidity_sensor.is_open()) {
            return std::unexpected(Error::OpenFailed);
        }
        int humidity = 0;
        if (!(humidity_sensor >> humidity)) {
            if (attempt + 1 < kMaxAttempts) {
                std::this_thread::sleep_for(kretryDelay);
                continue;
            }
            break;
        }

        return Reading{temperature, humidity};
    }
    return std::unexpected(Error::ReadFailed);
}

int main() {
    Dht11Reader sensor{"/sys/bus/iio/devices/iio:device0/in_temp_input",
                       "/sys/bus/iio/devices/iio:device0/in_humidityrelative_input"};
    auto reading = sensor.read();
    if (!reading) {
        std::cerr << "Failed to read sensor\n";
        return 1;
    }
    std::cout << "Temperature: " << reading->millidegrees << " millidegrees\n";
    std::cout << "Relative Humidity: " << reading->humidity_millipercent << " millipercent\n";
    return 0;
}

