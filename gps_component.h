#include "esphome.h"
#include <SparkFun_u-blox_GNSS_Arduino_Library.h>

class SparkFunGPSComponent : public PollingComponent {
 public:
  SFE_UBLOX_GNSS myGNSS;
  Sensor *latitude_sensor = new Sensor();
  Sensor *longitude_sensor = new Sensor();
  Sensor *altitude_sensor = new Sensor();
  Sensor *satellites_sensor = new Sensor();

  // Poll every 1 second (1000 ms)
  SparkFunGPSComponent() : PollingComponent(1000) {}

  void setup() override {
    // Initialize Wire (I2C) - ESPHome handles the pin setup via the i2c component
    Wire.begin();

    // Initialize the GNSS sensor
    // We pass 'Wire' and the I2C address (default is 0x42)
    if (myGNSS.begin(Wire) == false) {
      ESP_LOGE("custom_gps", "u-blox GNSS not detected at default I2C address. Please check wiring.");
      this->mark_failed();
      return;
    }

    myGNSS.setI2COutput(COM_TYPE_UBX); // Minimize I2C traffic by only outputting UBX
    myGNSS.saveConfig_OnTheFly(); // Save configuration
    
    ESP_LOGI("custom_gps", "u-blox GNSS connected successfully");
  }

  void update() override {
    // Check for new data
    // getLatitude() and getLongitude() return values in degrees * 10^-7
    long lat = myGNSS.getLatitude();
    long lon = myGNSS.getLongitude();
    long alt = myGNSS.getAltitude();
    byte sats = myGNSS.getSIV();

    // Convert to degrees (float)
    float lat_f = lat / 10000000.0;
    float lon_f = lon / 10000000.0;
    float alt_f = alt / 1000.0; // Convert mm to meters

    // Publish to sensors if we have a valid fix (or just publish raw)
    latitude_sensor->publish_state(lat_f);
    longitude_sensor->publish_state(lon_f);
    altitude_sensor->publish_state(alt_f);
    satellites_sensor->publish_state(sats);
    
    // Log data for debugging
    ESP_LOGD("custom_gps", "Lat: %f, Lon: %f, Sats: %d", lat_f, lon_f, sats);
  }
};
