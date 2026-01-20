/* =========================================================
   ROS2 DIFFERENTIAL DRIVE FIRMWARE
   Raspberry Pi Pico + 2x L298N + 4 Encoders
   Serial Bridge Compatible
   ---------------------------------------------------------
   Author : Pranav S Pillai
   License: MIT
   ========================================================= */

#define LED LED_BUILTIN

// ================= MOTOR PINS =================
#define PWM_L1 2
#define IN1_L1 3
#define IN2_L1 4

#define PWM_L2 5
#define IN1_L2 6
#define IN2_L2 7

#define PWM_R1 8
#define IN1_R1 9
#define IN2_R1 10

#define PWM_R2 11
#define IN1_R2 12
#define IN2_R2 13

// ================= ENCODER PINS =================
#define LF_A 14
#define LF_B 15
#define LR_A 16
#define LR_B 17
#define RF_A 18
#define RF_B 19
#define RR_A 20
#define RR_B 21

// ================= GLOBALS =================
volatile long enc_lf = 0;
volatile long enc_lr = 0;
volatile long enc_rf = 0;
volatile long enc_rr = 0;

int speedVal = 200;
unsigned long last_cmd_time = 0;
unsigned long last_pub = 0;

#define CMD_TIMEOUT 500

// ================= ENCODER ISR =================
void isr_lf() { digitalRead(LF_B) ? enc_lf++ : enc_lf--; }
void isr_lr() { digitalRead(LR_B) ? enc_lr++ : enc_lr--; }
void isr_rf() { digitalRead(RF_B) ? enc_rf++ : enc_rf--; }
void isr_rr() { digitalRead(RR_B) ? enc_rr++ : enc_rr--; }

// ================= MOTOR CONTROL =================
void setSide(int p1, int i1_1, int i1_2,
             int p2, int i2_1, int i2_2,
             int speed) {

  speed = constrain(speed, -255, 255);

  int in1 = (speed > 0);
  int in2 = (speed < 0);

  if (speed == 0) in1 = in2 = LOW;

  digitalWrite(i1_1, in1);
  digitalWrite(i1_2, in2);
  analogWrite(p1, abs(speed));

  digitalWrite(i2_1, in1);
  digitalWrite(i2_2, in2);
  analogWrite(p2, abs(speed));
}

void stopAllMotors() {
  setSide(PWM_L1, IN1_L1, IN2_L1, PWM_L2, IN1_L2, IN2_L2, 0);
  setSide(PWM_R1, IN1_R1, IN2_R1, PWM_R2, IN1_R2, IN2_R2, 0);
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  pinMode(LED, OUTPUT);
  digitalWrite(LED, HIGH);

  int motorPins[] = {
    PWM_L1, IN1_L1, IN2_L1,
    PWM_L2, IN1_L2, IN2_L2,
    PWM_R1, IN1_R1, IN2_R1,
    PWM_R2, IN1_R2, IN2_R2
  };

  for (int i = 0; i < 12; i++)
    pinMode(motorPins[i], OUTPUT);

  pinMode(LF_A, INPUT_PULLUP); pinMode(LF_B, INPUT_PULLUP);
  pinMode(LR_A, INPUT_PULLUP); pinMode(LR_B, INPUT_PULLUP);
  pinMode(RF_A, INPUT_PULLUP); pinMode(RF_B, INPUT_PULLUP);
  pinMode(RR_A, INPUT_PULLUP); pinMode(RR_B, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(LF_A), isr_lf, RISING);
  attachInterrupt(digitalPinToInterrupt(LR_A), isr_lr, RISING);
  attachInterrupt(digitalPinToInterrupt(RF_A), isr_rf, RISING);
  attachInterrupt(digitalPinToInterrupt(RR_A), isr_rr, RISING);

  stopAllMotors();
}

// ================= LOOP =================
void loop() {

  if (Serial.available()) {
    char cmd = Serial.read();
    last_cmd_time = millis();

    if (cmd == 'F') {
      setSide(PWM_L1, IN1_L1, IN2_L1, PWM_L2, IN1_L2, IN2_L2, speedVal);
      setSide(PWM_R1, IN1_R1, IN2_R1, PWM_R2, IN1_R2, IN2_R2, speedVal);
    }
    else if (cmd == 'B') {
      setSide(PWM_L1, IN1_L1, IN2_L1, PWM_L2, IN1_L2, IN2_L2, -speedVal);
      setSide(PWM_R1, IN1_R1, IN2_R1, PWM_R2, IN1_R2, IN2_R2, -speedVal);
    }
    else if (cmd == 'L') {
      setSide(PWM_L1, IN1_L1, IN2_L1, PWM_L2, IN1_L2, IN2_L2, -speedVal);
      setSide(PWM_R1, IN1_R1, IN2_R1, PWM_R2, IN1_R2, IN2_R2, speedVal);
    }
    else if (cmd == 'R') {
      setSide(PWM_L1, IN1_L1, IN2_L1, PWM_L2, IN1_L2, IN2_L2, speedVal);
      setSide(PWM_R1, IN1_R1, IN2_R1, PWM_R2, IN1_R2, IN2_R2, -speedVal);
    }
    else if (cmd == 'S') {
      stopAllMotors();
    }
    else if (cmd == 'Z') {
      enc_lf = enc_lr = enc_rf = enc_rr = 0;
    }
  }

  if (millis() - last_cmd_time > CMD_TIMEOUT) {
    stopAllMotors();
  }

  if (millis() - last_pub >= 50) {
    noInterrupts();
    long left = (enc_lf + enc_lr) / 2;
    long right = (enc_rf + enc_rr) / 2;
    interrupts();

    Serial.print("E:");
    Serial.print(left);
    Serial.print(":");
    Serial.println(right);

    last_pub = millis();
  }
}
