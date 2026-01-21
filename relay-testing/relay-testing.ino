/*
  Relay operation testing

  followed instructions:
  https://learn.adafruit.com/mini-relay-featherwings/pinouts
*/

const int setPin = A0;
const int unsetPin = A1;

void setup() {
  pinMode(setPin, OUTPUT);
  pinMode(unsetPin, OUTPUT);
}

void loop() {
  setRelay();
  delay(3000);
  unsetRelay();
  delay(3000);
}

void setRelay() {
  // green LED should let you know relay has been set
  digitalWrite(setPin, HIGH);
  delay(10);
  digitalWrite(setPin, LOW);
}

void unsetRelay() {
  // red LED should let you know relay has been unset
  digitalWrite(unsetPin, HIGH);
  delay(10);
  digitalWrite(unsetPin, LOW);
}