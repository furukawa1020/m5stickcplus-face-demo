#include <M5StickCPlus.h>
#include <esp32-hal-ledc.h>  // LEDC 関数利用のため

#define TAP_THRESHOLD 1.5         // 横方向加速度の閾値
#define LIFT_THRESHOLD 1.5        // Z軸加速度の閾値
#define ROTATION_THRESHOLD 120.0  // ジャイロ回転速度の閾値

#define SPEAKER_PIN 25            // スピーカー（ブザー）ピン番号

struct Feature {
  int type;
  int variation;
};

struct Expression {
  Feature eyes;
  Feature mouth;
  Feature cheeks;
};

Expression currentExpression;

const int speakerChannel = 0;     // LEDC チャンネル番号
const int pwmResolution  = 8;       // PWM 分解能（8ビット）

// アイドル状態での目アニメーション用タイマー
unsigned long lastEyeUpdate = 0;
const unsigned long eyeUpdateInterval = 3000; // 約3秒ごとに更新
bool normalState = true;  // 現在アイドル状態かどうか

// 関数プロトタイプ
void showNormalExpression();
void displayExpression(Expression exp);
void drawEyes(int type);
void drawMouth(int type);
void drawCheeks(int type);
void showSurprisedExpression();
void showHappyExpression();
void showDizzyExpression();
void playSurprisedSound();
void playHappySound();
void playDizzySound();
void playTone(uint32_t frequency, uint32_t duration);
void updateNormalEyes();
void showTalkingExpression();

void setup() {
  M5.begin();
  Wire.begin();
  M5.Imu.Init();
  M5.Lcd.setRotation(3);
  M5.Lcd.fillScreen(BLACK);

  // LEDC の初期化：指定チャンネルにスピーカーピンをアタッチ
  ledcSetup(speakerChannel, 2000, pwmResolution);
  ledcAttachPin(SPEAKER_PIN, speakerChannel);
  
  // 初期状態は「無の顔」
  showNormalExpression();
}

void loop() {
  M5.update();
  
  float accelX, accelY, accelZ;
  float gyroX, gyroY, gyroZ;
  M5.Imu.getAccelData(&accelX, &accelY, &accelZ);
  M5.Imu.getGyroData(&gyroX, &gyroY, &gyroZ);
  
  // センサーイベントの検出（タップ、持ち上げ、回転）
  if (abs(accelX) > TAP_THRESHOLD) {
    normalState = false;
    showSurprisedExpression();
    playSurprisedSound();
    delay(500);
    showNormalExpression();
  }
  if (accelZ > LIFT_THRESHOLD) {
    normalState = false;
    showHappyExpression();
    playHappySound();
    delay(500);
    showNormalExpression();
  }
  if (abs(gyroX) > ROTATION_THRESHOLD || abs(gyroY) > ROTATION_THRESHOLD) {
    normalState = false;
    showDizzyExpression();
    playDizzySound();
    delay(500);
    showNormalExpression();
  }
  
  // ボタンAが押されたら「しゃべっている」モードに移行
  if (M5.BtnA.wasPressed()) {
    normalState = false;
    showTalkingExpression();
    showNormalExpression();
  }
  
  // アイドル状態の場合、一定間隔で目の位置を更新して「きょろきょろ」させる
  if(normalState && (millis() - lastEyeUpdate > eyeUpdateInterval)) {
    lastEyeUpdate = millis();
    updateNormalEyes();
  }
}

// LEDC を用いて指定した周波数・時間で音を出す関数
void playTone(uint32_t frequency, uint32_t duration) {
  ledcWriteTone(speakerChannel, frequency);
  delay(duration);
  ledcWriteTone(speakerChannel, 0);
}

// 無表情（無の顔）：目は点、口は直線、頬なし
void showNormalExpression() {
  currentExpression.eyes.type = 0;    // 目：点
  currentExpression.mouth.type = 0;     // 口：直線
  currentExpression.cheeks.type = 0;    // 頬なし
  normalState = true;
  displayExpression(currentExpression);
}

// LCD に表情を描画
void displayExpression(Expression exp) {
  M5.Lcd.fillScreen(BLACK);
  drawEyes(exp.eyes.type);
  drawMouth(exp.mouth.type);
  drawCheeks(exp.cheeks.type);
}

// 驚いた表情：大きな円形の目、丸い口
void showSurprisedExpression() {
  M5.Lcd.fillScreen(BLACK);
  drawEyes(1);
  drawMouth(2);
  //drawCheeks(0);  // 必要に応じて
}

// 嬉しい表情：点の目、少し上向きの口、頬あり
void showHappyExpression() {
  M5.Lcd.fillScreen(BLACK);
  drawEyes(0);
  drawMouth(1);
  drawCheeks(1);
}

// めまいの表情：斜線の目、直線の口
void showDizzyExpression() {
  M5.Lcd.fillScreen(BLACK);
  drawEyes(2);
  drawMouth(0);
  drawCheeks(0);
}

// 驚いた音の再生（複雑なパターン）
void playSurprisedSound() {
  int variant = random(2);
  if (variant == 0) {
    playTone(1000, 150);
    delay(100);
    playTone(1200, 150);
    delay(50);
    playTone(1000, 150);
    delay(50);
    playTone(800, 200);
  } else {
    playTone(1200, 100);
    delay(50);
    playTone(1400, 100);
    delay(50);
    playTone(1200, 100);
    delay(50);
    playTone(1000, 150);
    delay(100);
    playTone(800, 150);
  }
}

// 嬉しい音の再生（メロディ風パターン）
void playHappySound() {
  int variant = random(2);
  if (variant == 0) {
    playTone(600, 80);
    delay(50);
    playTone(700, 80);
    delay(50);
    playTone(800, 80);
    delay(50);
    playTone(900, 80);
    delay(50);
    playTone(800, 80);
    delay(50);
    playTone(700, 80);
    delay(50);
    playTone(600, 80);
  } else {
    playTone(650, 70);
    delay(50);
    playTone(750, 70);
    delay(50);
    playTone(850, 70);
    delay(50);
    playTone(950, 70);
    delay(50);
    playTone(850, 70);
    delay(50);
    playTone(750, 70);
    delay(50);
    playTone(650, 70);
  }
}

// めまいの音の再生（不規則なパターン）
void playDizzySound() {
  int variant = random(2);
  if (variant == 0) {
    playTone(400, 100);
    delay(50);
    playTone(500, 100);
    delay(50);
    playTone(300, 100);
    delay(50);
    playTone(400, 100);
    delay(50);
    playTone(600, 100);
    delay(50);
    playTone(300, 100);
  } else {
    playTone(350, 120);
    delay(60);
    playTone(450, 120);
    delay(60);
    playTone(550, 120);
    delay(60);
    playTone(450, 120);
    delay(60);
    playTone(350, 120);
  }
}

// アイドル状態で、目をランダムに動かして「きょろきょろ」させる
void updateNormalEyes() {
  // 既存の目の描画領域を消去
  M5.Lcd.fillRect(50 - 5, 40 - 5, 10, 10, BLACK);
  M5.Lcd.fillRect(140 - 5, 40 - 5, 10, 10, BLACK);
  
  int leftEyeX = 50 + random(-3, 4);
  int leftEyeY = 40 + random(-3, 4);
  int rightEyeX = 140 + random(-3, 4);
  int rightEyeY = 40 + random(-3, 4);
  
  M5.Lcd.fillCircle(leftEyeX, leftEyeY, 2, WHITE);
  M5.Lcd.fillCircle(rightEyeX, rightEyeY, 2, WHITE);
}

// ボタン押下で「しゃべっている」モードを実現する関数
void showTalkingExpression() {
  unsigned long startTime = millis();
  // 3秒間、口の形をランダムに変えながら、音も発生（会話中のような演出）
  while (millis() - startTime < 3000) {
    currentExpression.mouth.type = random(0, 3);  // 0～2の口の形をランダム選択
    displayExpression(currentExpression);
    playTone(800 + random(0, 200), 50);
    delay(100);
    M5.update();
  }
}

// --------------------
// 以下、描画関数の定義
// --------------------

// 目の描画（type: 0 = 点, 1 = 円, 2 = 斜線）
void drawEyes(int type) {
  int leftEyeX = 50;
  int rightEyeX = 140;
  int eyeY = 40;
  switch (type) {
    case 0:
      M5.Lcd.fillCircle(leftEyeX, eyeY, 2, WHITE);
      M5.Lcd.fillCircle(rightEyeX, eyeY, 2, WHITE);
      break;
    case 1:
      M5.Lcd.drawCircle(leftEyeX, eyeY, 8, WHITE);
      M5.Lcd.drawCircle(rightEyeX, eyeY, 8, WHITE);
      break;
    case 2:
      M5.Lcd.drawLine(leftEyeX - 5, eyeY - 5, leftEyeX + 5, eyeY + 5, WHITE);
      M5.Lcd.drawLine(leftEyeX - 5, eyeY + 5, leftEyeX + 5, eyeY - 5, WHITE);
      M5.Lcd.drawLine(rightEyeX - 5, eyeY - 5, rightEyeX + 5, eyeY + 5, WHITE);
      M5.Lcd.drawLine(rightEyeX - 5, eyeY + 5, rightEyeX + 5, eyeY - 5, WHITE);
      break;
  }
}

// 口の描画（type: 0 = 直線, 1 = 少し上向き, 2 = 丸い口）
void drawMouth(int type) {
  int mouthX = 80;
  int mouthY = 100;
  switch (type) {
    case 0:
      M5.Lcd.drawLine(mouthX, mouthY, mouthX + 40, mouthY, WHITE);
      break;
    case 1:
      M5.Lcd.drawLine(mouthX + 10, mouthY + 5, mouthX + 30, mouthY + 5, WHITE);
      break;
    case 2:
      M5.Lcd.fillCircle(mouthX + 20, mouthY + 5, 10, WHITE);
      break;
  }
}

// 頬の描画（type: 1 = 頬あり、それ以外は描画しない）
void drawCheeks(int type) {
  if (type == 1) {
    M5.Lcd.fillCircle(40, 95, 5, RED);
    M5.Lcd.fillCircle(160, 95, 5, RED);
  }
}


