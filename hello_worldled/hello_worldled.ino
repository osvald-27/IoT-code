void setup() {
  pinMode(8, OUTPUT);
  pinMode(13, OUTPUT);
}

void loop() {
  digitalWrite(8, HIGH);
  digitalWrite(13, HIGH);
  for (volatile long i = 0; i < 200000; i++); // ~1 second loop
  digitalWrite(8, LOW);
  digitalWrite(13, LOW);
  for (volatile long i = 0; i < 200000; i++);
}
