#include <Arduino.h>
#include <SensirionI2cSht4x.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include <Adafruit_BMP085.h>
#include <QMC5883LCompass.h>

SensirionI2cSht4x sensor;
static char errorMessage[64];
static int16_t error;
#ifdef NO_ERROR
#undef NO_ERROR
#endif
#define NO_ERROR 0

#define SCL 44
#define SDA 43

// Initialize sensor objects
Adafruit_MPU6050 mpu;
Adafruit_BMP085 bmp;
QMC5883LCompass compass;

void initializeQMC5883L() {

  compass.init();

  // compass.setCalibrationOffsets(-336.00, -179.00, 47.00);
  // compass.setCalibrationScales(1.05, 0.94, 1.02);

}

void initializeMPU6050() {
  // Check if the MPU6050 sensor is detected
  if (!mpu.begin()) {
    Serial.println("Failed to find MPU6050 chip");
    while (1)
      ;  // Halt if sensor not found
  }
  Serial.println("MPU6050 Found!");

  // set accelerometer range to +-8G
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);

  // set gyro range to +- 500 deg/s
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);

  // set filter bandwidth to 21 Hz
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  Serial.println("");
  delay(100);
}

void initializeBMP180() {
  // Start BMP180 initialization
  if (!bmp.begin()) {
    Serial.println("Could not find a valid BMP180 sensor, check wiring!");
    while (1)
      ;  // Halt if sensor not found
  }
  Serial.println("BMP180 Found!");
}

void setup() {
  // Initialize serial communication at 9600 bits per second:
  Serial.begin(9600);

  // Init SHT41 sensor
  Wire.begin(SDA, SCL); //SDA, SCL
  sensor.begin(Wire, SHT40_I2C_ADDR_44);

  sensor.softReset();
  delay(10);
  uint32_t serialNumber = 0;
  error = sensor.serialNumber(serialNumber);
  if (error != NO_ERROR) {
      Serial.print("Error trying to execute serialNumber(): ");
      errorToString(error, errorMessage, sizeof errorMessage);
      Serial.println(errorMessage);
      return;
  }
  Serial.print("serialNumber: ");
  Serial.print(serialNumber);
  Serial.println();

  // Initialize the MPU6050 sensor (accelerometer and gyroscope)
  initializeMPU6050();

  // Enable I2C bypass on MPU6050 to directly access the QMC5883L magnetometer
  mpu.setI2CBypass(true);

  // Initialize the QMC5883L magnetometer sensor
  initializeQMC5883L();

  // Initialize BMP180 barometric sensor
  initializeBMP180();
}

void readRotarySensor()
{
    const int sensorPin = A2; // Analog pin connected to the rotary sensor
    int sensorValue = analogRead(sensorPin); // Read the sensor value

    //convert to voltage
    float voltage = sensorValue * (3.3 / 4095.0); // ESP32 ADC is 12-bit, so max value is 4095 for 3.3V

    // Print the sensor value to the Serial Monitor
    Serial.print("Default/Rotary Sensor[V]: ");
    Serial.println(voltage);
}

// ky-035 magnet sensor reading function
void readMagnetSensor() {
    const int sensorPin = A0; // Analog pin connected to the magnet sensor
    int sensorValue = analogRead(sensorPin); // Read the sensor value

    //convert to voltage
    float voltage = sensorValue * (3.3 / 4095.0); // ESP32 ADC is 12-bit, so max value is 4095 for 3.3V

    // Print the sensor value to the Serial Monitor
    Serial.print("Default/Magnet Sensor[V]: ");
    Serial.println(voltage);
}

// SHT41 humidity sensor reading function
void readHumidityAndTemperatureSensor() {
    float aTemperature = 0.0;
    float aHumidity = 0.0;
    error = sensor.measureLowestPrecision(aTemperature, aHumidity);
    if (error != NO_ERROR) {
        Serial.print("Error trying to execute measureLowestPrecision(): ");
        errorToString(error, errorMessage, sizeof errorMessage);
        Serial.println(errorMessage);
        return;
    }
    Serial.print("Temperature/SHT41 Temperature[°C]: ");
    Serial.println(aTemperature);
    Serial.print("Temperature/SHT41 Humidity[%]: ");
    Serial.println(aHumidity);
}

void readQMC5883L() {
  int x, y, z, a;
	char myArray[3];
	
	compass.read();
  
	x = compass.getX();
	y = compass.getY();
	z = compass.getZ();
	
	a = compass.getAzimuth();

	compass.getDirection(myArray, a);
  
	Serial.print("Compass/QMC5883L X[raw]: ");
	Serial.println(x);

	Serial.print("Compass/QMC5883L Y[raw]: ");
	Serial.println(y);

	Serial.print("Compass/QMC5883L Z[raw]: ");
	Serial.println(z);

	Serial.print("Compass/QMC5883L Azimuth[raw]: ");
	Serial.println(a);

	Serial.print("Compass/QMC5883L Direction 0[raw]: ");
	Serial.println(myArray[0]);
  Serial.print("Compass/QMC5883L Direction 1[raw]: ");
	Serial.println(myArray[1]);
  Serial.print("Compass/QMC5883L Direction 2[raw]: ");
	Serial.println(myArray[2]);
}

void readMPU6050() {
  /* Get new sensor events with the readings */
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  /* Print out the values */
  Serial.print("Acceleration/MPU6050 X[m/s^2]: ");
  Serial.println(a.acceleration.x);
  Serial.print("Acceleration/MPU6050 Y[m/s^2]: ");
  Serial.println(a.acceleration.y);
  Serial.print("Acceleration/MPU6050 Z[m/s^2]: ");
  Serial.println(a.acceleration.z);

  Serial.print("Rotation/MPU6050 X[rad/s]: ");
  Serial.println(g.gyro.x);
  Serial.print("Rotation/MPU6050 Y[rad/s]: ");
  Serial.println(g.gyro.y);
  Serial.print("Rotation/MPU6050 Z[rad/s]: ");
  Serial.println(g.gyro.z);

  Serial.print("Temperature/MPU6050 Temperature[°C]: ");
  Serial.println(temp.temperature);;
}

void readBMP180() {
  Serial.print("Temperature/BMP180 Temperature[°C]: ");
  Serial.println(bmp.readTemperature());

  Serial.print("Temperature/BMP180 Preasure[Pa]: ");
  Serial.println(bmp.readPressure());

  // Calculate altitude assuming 'standard' barometric
  // pressure of 1013.25 millibar = 101325 Pascal
  Serial.print("Altitude/BMP180 Altitude[m]: ");
  Serial.println(bmp.readAltitude());

  Serial.print("Temperature/BMP180 Pressure at sealevel[Pa]: ");
  Serial.println(bmp.readSealevelPressure());
}

void loop() {
  readMagnetSensor();
  readRotarySensor();
  readHumidityAndTemperatureSensor();
  readQMC5883L();
  readMPU6050();
  readBMP180();
  delay(100);
}