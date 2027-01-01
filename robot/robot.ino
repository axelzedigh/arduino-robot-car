#include <Servo.h>
int pinLB=6; // define pin6 as left back connect with IN1
int pinLF=9; // define pin9 as left forward connect with IN2
int pinRB=10; // define pin10 as right back connect with IN3
int pinRF=11; // define pin11 as right back connect with IN4
int pinENA=3; // PWM speed control, connect with ENA
int pinENB=5; // PWM speed control, connect with ENB
int baseSpeed=75; // forward speed for both motors, 0-255 (255 = full speed)
int trimA=0; // extra speed for the ENA side, use to make the robot drive straight
int trimB=10; // extra speed for the ENB side, use to make the robot drive straight
int speedA=baseSpeed+trimA; // ENA side motor speed
int speedB=baseSpeed+trimB; // ENB side motor speed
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

const int maxDistance = 400; // cm, used when there is no echo
const unsigned long echoTimeout = 25000; // us, about 4 m
const int servoCenter = 90; // servo angle: straight ahead
const int servoLeft = 150; // servo angle: left
const int servoRight = 20; // servo angle: right
int Fspeedd = 0; // forward distance
int Rspeedd = 0; // right distance
int Lspeedd = 0; // left distance
enum Direction { NONE, FORWARD, LEFT, RIGHT, TURN_AROUND };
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
  Fspeedd = measure(servoCenter, 0, "F"); // read forward distance
  if(Fspeedd < 10) // if distance less then 10
  {
    stopp(1);
  }

  if(Fspeedd < 25) // if distance less than 25
  {
    stopp(1);
    Lspeedd = measure(servoLeft, delay_time, "L");
    delay(delay_time);
    Rspeedd = measure(servoRight, delay_time, "R");
    delay(delay_time);

    if(Lspeedd > Rspeedd) // if left distance more than right distance
    {
      directionn = LEFT;
    }

    if(Lspeedd <= Rspeedd) // if left distance not more than right distance
    {
      directionn = RIGHT;
    }

    if (Lspeedd < 10 && Rspeedd < 10) // if both distances are very small
    {
      directionn = TURN_AROUND;
    }
  }
  else
  {
    directionn = FORWARD; // forward go
  }
}

int pingOnce() // one ultrasonic reading in cm, maxDistance if no echo
{
  digitalWrite(outputPin, LOW);
  delayMicroseconds(2);
  digitalWrite(outputPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(outputPin, LOW);
  unsigned long duration = pulseIn(inputPin, HIGH, echoTimeout);
  if(duration == 0) return maxDistance; // no echo = nothing in range
  float distance = duration/5.8/10;
  if(distance > maxDistance) return maxDistance;
  return (int)distance;
}

int readDistance() // median of 3 readings to ignore single bad values
{
  int a = pingOnce();
  delay(30);
  int b = pingOnce();
  delay(30);
  int c = pingOnce();
  if((a <= b && b <= c) || (c <= b && b <= a)) return b;
  if((b <= a && a <= c) || (c <= a && a <= b)) return a;
  return c;
}

int measure(int angle, int settleMs, const char* label) // point servo, wait, return distance in cm
{
  myservo.write(angle);
  delay(settleMs);
  int distance = readDistance();
  Serial.print(label);
  Serial.print(" distance:");
  Serial.println(distance);
  return distance;
}

void periodicScan() // stop, look around, and turn toward the most open direction
{
  stopp(1);
  Lspeedd = measure(servoLeft, delay_time, "L");
  delay(delay_time);
  Rspeedd = measure(servoRight, delay_time, "R");
  delay(delay_time);
  myservo.write(servoCenter);
  delay(delay_time);
  Fspeedd = measure(servoCenter, 0, "F");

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
  myservo.write(servoCenter);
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

  if(directionn == TURN_AROUND)
  {
    turnL(12); // about a U-turn, tune if needed
    Serial.print(" Turn around ");
  }
  if(directionn == RIGHT)
  {
    turnR(6);
    Serial.print(" Right ");
  }
  if(directionn == LEFT)
  {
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