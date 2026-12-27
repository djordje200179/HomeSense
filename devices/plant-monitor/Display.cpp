#include "Display.hpp"

DisplayClass Display;

constexpr char DEGREE = '\xF8';

bool DisplayClass::begin() {
    if (!display.begin(SSD1306_SWITCHCAPVCC, I2C_ADDRESS)) {
        Serial.println(F("ERROR: Display initialization failed!"));
        return false;
    }

    display.cp437(true);
    display.setTextColor(SSD1306_WHITE);

    Serial.println(F("Display initialized!"));
    return true;
}

void DisplayClass::refresh(const std::optional<ClimateReading>& climate,
                           const std::optional<SoilReading>& soil,
                           const std::optional<IPAddress>& address,
                           const std::optional<time_t>& currentTime) {
    display.clearDisplay();

    display.setTextSize(1);
    display.setCursor(0, 0);

    display.print(F("Temperature: "));
    if (climate)
        display.print(climate->temperature, 1);
    else
        display.print(F("--.-"));
    display.print(DEGREE);
    display.println('C');

    display.print(F("Humidity: "));
    if (climate)
        display.print(climate->humidity, 1);
    else
        display.print(F("--.-"));
    display.println('%');

    display.print(F("Soil moisture: "));
    if (soil)
        display.print(soil->moisture);
    else
        display.print(F("--"));
    display.println('%');

    display.println();

    if (currentTime) {
        tm local{};
        char dateTimeText[13];
        if (localtime_r(&*currentTime, &local) &&
            strftime(dateTimeText, sizeof(dateTimeText), "%d.%m. %H:%M", &local) != 0) {
            display.println(dateTimeText);
        } else {
            Serial.println(F("ERROR: Failed to format current date and time!"));
            display.println(F("--.--. --:--"));
        }
    } else
        display.println(F("--.--. --:--"));

    display.print(F("Address: "));
    if (address)
        display.println(*address);
    else
        display.println(F("---"));

    display.display();
}
