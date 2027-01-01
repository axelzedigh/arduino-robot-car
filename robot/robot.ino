#include <Servo.h>
int pinLB=6; // define pin6 as left back connect with IN1
int pinLF=9; // define pin9 as left forward connect with IN2
int pinRB=10; // define pin10 as right back connect with IN3
int pinRF=11; // define pin11 as right back connect with IN4
int pinENA=3; // PWM speed control, connect with ENA
int pinENB=5; // PWM speed control, connect with ENB
int speedA=72; // ENA side motor speed, 0-255 (255 = full speed)
int speedB=80; // ENB side motor speed, 0-255 (255 = full speed)
int kickSpeed=200; // short burst speed when starting forward from standstill
int kickTime=100; // kick-start duration in ms
int turnSpeed=150; // motor speed while turning in place, 0-255
bool movingForward=false; // true while already driving forward

unsigned long scanInterval=10000; // look around after driving forward this long (ms)
unsigned long lastScan=0; // time of last scan or obstacle reaction
int scanMargin=20; // a side needs this many cm more than front to turn

// Changed to match your existing wiring:
// TRIG -> A0, ECHO -> A1
int inputPin = A1; // ultrasonic receive pin (Echo)
int outputPin = A0; // ultrasonic send pin (Trig)

int Fspeedd = 0; // forward distance
int Rspeedd = 0; // right distance
int Lspeedd = 0; // left distance
enum Direction { NONE, FORWARD, LEFT, RIGHT, REVERSE };
Direction directionn = NONE; // chosen driving direction
Servo myservo; // new myservo
int delay_time = 250; // set stable time

void setup()
{
  Serial.begin(9600);
  pinMode(pinLB,OUTPUT);
  pinMode(pinLF,OUTPUT);
  pinMode(pinRB,OUTPUT);
  pinMode(pinRF,OUTPUT);
  pinMode(inputPin, INPUT);
  pinMode(outputPin, OUTPUT);
  pinMode(pinENA,OUTPUT);
  pinMode(pinENB,OUTPUT);
  analogWrite(pinENA, speedA);
  analogWrite(pinENB, speedB);
  myservo.attach(7); // define the servo pin
}

void advance(int a) // forward
{
  if(!movingForward) // kick-start so both motors start evenly
  {
    analogWrite(pinENA, kickSpeed);
    analogWrite(pinENB, kickSpeed);
    digitalWrite(pinRB,LOW);
    digitalWrite(pinRF,HIGH);
    digitalWrite(pinLB,LOW);
    digitalWrite(pinLF,HIGH);
    delay(kickTime);
    analogWrite(pinENA, speedA);
    analogWrite(pinENB, speedB);
    movingForward = true;
  }
  digitalWrite(pinRB,LOW);
  digitalWrite(pinRF,HIGH);
  digitalWrite(pinLB,LOW);
  digitalWrite(pinLF,HIGH);
  delay(a * 15);
}

void turnR(int d) //turn right
{
  movingForward = false;
  analogWrite(pinENA, turnSpeed);
  analogWrite(pinENB, turnSpeed);
  digitalWrite(pinRB,LOW);
  digitalWrite(pinRF,HIGH);
  digitalWrite(pinLB,HIGH);
  digitalWrite(pinLF,LOW);
  delay(d * 50);
  analogWrite(pinENA, speedA);
  analogWrite(pinENB, speedB);
}

void turnL(int e) //turn left
{
  movingForward = false;
  analogWrite(pinENA, turnSpeed);
  analogWrite(pinENB, turnSpeed);
  digitalWrite(pinRB,HIGH);
  digitalWrite(pinRF,LOW);
  digitalWrite(pinLB,LOW);
  digitalWrite(pinLF,HIGH);
  delay(e * 50);
  analogWrite(pinENA, speedA);
  analogWrite(pinENB, speedB);
}

void stopp(int f) //stop
{
  movingForward = false;
  digitalWrite(pinRB,HIGH);
  digitalWrite(pinRF,HIGH);
  digitalWrite(pinLB,HIGH);
  digitalWrite(pinLF,HIGH);
  delay(f * 100);
}

void back(int g) //back
{
  movingForward = false;
  digitalWrite(pinRB,HIGH);
  digitalWrite(pinRF,LOW);
  digitalWrite(pinLB,HIGH);
  digitalWrite(pinLF,LOW);
  delay(g * 300);
}

void detection() //test the distance of different direction
{
  int delay_time = 250; //
  delay(200);
  ask_pin_F(); // read forward distance
  if(Fspeedd < 10) // if distance less then 10
  {
    stopp(1);
    back(2);
  }

  if(Fspeedd < 25) // if distance less than 25
  {
    stopp(1);
    ask_pin_L();
    delay(delay_time);
    ask_pin_R();
    delay(delay_time);

    if(Lspeedd > Rspeedd) // if left distance more than right distance
    {
      directionn = LEFT;
    }

    if(Lspeedd <= Rspeedd) // if left distance not more than right distance
    {
      directionn = RIGHT;
    }

    // FIXED: this condition was missing in your original code
    if (Lspeedd < 10 && Rspeedd < 10) // if both distances are very small
    {
      directionn = REVERSE;
    }
  }
  else
  {
    directionn = FORWARD; // forward go
  }
}

void ask_pin_F() // test forward distance
{
  myservo.write(90);
  digitalWrite(outputPin, LOW);
  delayMicroseconds(2);
  digitalWrite(outputPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(outputPin, LOW);
  float Fdistance = pulseIn(inputPin, HIGH);
  Fdistance= Fdistance/5.8/10;
  Serial.print("F distance:");
  Serial.println(Fdistance);
  Fspeedd = Fdistance;
}

void ask_pin_L() // test left distance
{
  myservo.write(150);
  delay(delay_time);
  digitalWrite(outputPin, LOW);
  delayMicroseconds(2);
  digitalWrite(outputPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(outputPin, LOW);
  float Ldistance = pulseIn(inputPin, HIGH);
  Ldistance= Ldistance/5.8/10;
  Serial.print("L distance:");
  Serial.println(Ldistance);
  Lspeedd = Ldistance;
}

void ask_pin_R() // test right distance
{
  myservo.write(20);
  delay(delay_time);
  digitalWrite(outputPin, LOW);
  delayMicroseconds(2);
  digitalWrite(outputPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(outputPin, LOW);
  float Rdistance = pulseIn(inputPin, HIGH);
  Rdistance= Rdistance/5.8/10;
  Serial.print("R distance:");
  Serial.println(Rdistance);
  Rspeedd = Rdistance;
}

void periodicScan() // stop, look around, and turn toward the most open direction
{
  stopp(1);
  ask_pin_L();
  delay(delay_time);
  ask_pin_R();
  delay(delay_time);
  myservo.write(90);
  delay(delay_time);
  ask_pin_F();

  // More room on L -> turnL, more room on R -> turnR
  if(Lspeedd > Fspeedd + scanMargin && Lspeedd >= Rspeedd)
  {
    turnL(6);
    Serial.print(" Scan: Left ");
  }
  else if(Rspeedd > Fspeedd + scanMargin)
  {
    turnR(6);
    Serial.print(" Scan: Right ");
  }
  else
  {
    Serial.print(" Scan: Straight ");
  }
  lastScan = millis();
}

void loop()
{
  myservo.write(90);
  detection();

  if(directionn != FORWARD)
  {
    lastScan = millis(); // obstacle reaction counts as a fresh start
  }
  else if(millis() - lastScan >= scanInterval)
  {
    periodicScan();
    return;
  }

  if(directionn == REVERSE)
  {
    back(3);
    turnL(2);
    Serial.print(" Reverse ");
  }
  if(directionn == RIGHT)
  {
    back(1);
    turnR(6);
    Serial.print(" Right ");
  }
  if(directionn == LEFT)
  {
    back(1);
    turnL(6);
    Serial.print(" Left ");
  }
  if(directionn == FORWARD)
  {
    advance(1);
    Serial.print(" Advance ");
    Serial.print(" ");
  }
}