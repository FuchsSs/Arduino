// Include the necessary library for Kalman Filter
class SimpleKalmanFilter {
  public:
    SimpleKalmanFilter(float mea_e, float est_e, float q);
    float updateEstimate(float mea);
  
  private:
    float _err_measure;
    float _err_estimate;
    float _q;
    float _current_estimate;
    float _last_estimate;
    float _kalman_gain;
};

// Kalman filter implementation
SimpleKalmanFilter::SimpleKalmanFilter(float mea_e, float est_e, float q) {
  _err_measure = mea_e;
  _err_estimate = est_e;
  _q = q;
}

float SimpleKalmanFilter::updateEstimate(float mea) {
  _kalman_gain = _err_estimate / (_err_estimate + _err_measure);
  _current_estimate = _last_estimate + _kalman_gain * (mea - _last_estimate);
  _err_estimate = (1.0 - _kalman_gain) * _err_estimate + fabs(_last_estimate - _current_estimate) * _q;
  _last_estimate = _current_estimate;
  
  return _current_estimate;
}

// Define pins for HC-SR04 sensor
const int trigPin = 3;
const int echoPin = 2;

// Variables for the sensor
long duration;
float distance;

// Kalman filter instance
SimpleKalmanFilter distanceKalmanFilter(2, 2, 0.01);  // Initialize with your chosen parameters

void setup() {
  // Initialize Serial communication for debugging
  Serial.begin(9600);
  
  // Define pin modes for the ultrasonic sensor
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
}

void loop() {
  // Send a 10us pulse to trigger the ultrasonic sensor
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  // Read the echo time
  duration = pulseIn(echoPin, HIGH);
  
  // Calculate distance in cm
  distance = duration * 0.034 / 2;
  
  // Apply Kalman filter to the distance
  float filteredDistance = distanceKalmanFilter.updateEstimate(distance);
  
  // Output the filtered distance
  Serial.print("Filtered Distance: ");
  Serial.println(filteredDistance);

  // Small delay for stability
  delay(100);
}
