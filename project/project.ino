#include <Arduino.h>
#include <LiquidCrystal.h>
#include <Adafruit_NeoPixel.h>

constexpr uint8_t PIN_LED = 13;
constexpr uint8_t PIN_BTN_START = 4;
constexpr uint8_t PIN_BTN_NEXT  = 5;
constexpr uint8_t PIN_BTN_INT   = 2; 

constexpr uint8_t LCD_RS = 7;
constexpr uint8_t LCD_EN = 8;
constexpr uint8_t LCD_D4 = 9;
constexpr uint8_t LCD_D5 = 10;
constexpr uint8_t LCD_D6 = 11;
constexpr uint8_t LCD_D7 = 12;

constexpr uint8_t MATRIX_R = 10;
constexpr uint8_t MATRIX_C = 20;
constexpr uint16_t NUM_PIXELS = MATRIX_R * MATRIX_C;

constexpr uint8_t MAX_TASKS = 3;
constexpr uint8_t MAX_ALGOS = 5;

Adafruit_NeoPixel gStrip(NUM_PIXELS, PIN_LED, NEO_GRB + NEO_KHZ800);
LiquidCrystal gLcd(LCD_RS, LCD_EN, LCD_D4, LCD_D5, LCD_D6, LCD_D7);

struct Task {
  const char* name;
  uint8_t arrival;
  uint8_t duration;
  uint8_t deadline;
  uint8_t priority;
};

struct TaskSet {
  Task tasks[MAX_TASKS];
  uint8_t count;
};

struct Trace {
  uint8_t usedCols;
  uint8_t whoAtTime[64];
  bool deadlineMiss[MAX_TASKS];
};

static inline void traceInit(Trace &tr) {
  tr.usedCols = 0;
  for (uint8_t i=0;i<64;i++) tr.whoAtTime[i]=255;
  for (uint8_t i=0;i<MAX_TASKS;i++) tr.deadlineMiss[i]=false;
}

const TaskSet PRESETS[] = {
  { { {"t0",0,8,10,3}, {"t1",1,1,3,1}, {"t2",2,1,4,1} }, 3 },
  { { {"t0",0,4,8,1}, {"t1",1,3,10,3}, {"t2",3,2,10,3} }, 3 },
  { { {"t0",0,4,5,1}, {"t1",0,4,9,1}, {"t2",0,4,15,1} }, 3 },
  { { {"t0",0,6,15,1},{"t1",1,2,8,10},{"t2",2,5,13,5} }, 3 },
  { { {"t0",0,2,12,1},{"t1",0,2,12,1},{"t2",1,6,8,2} }, 3 },
  { { {"t0",0,2,3,1}, {"t1",0,2,3,2}, {"t2",0,2,3,3} }, 3 },
};
const uint8_t NUM_PRESETS = sizeof(PRESETS)/sizeof(PRESETS[0]);

enum AlgoId { A_FCFS=0, A_SJF, A_EDF, A_RR2, A_PRIO };

Trace results[MAX_ALGOS];

volatile bool gInterruptFlag = false;
void onInterrupt() { gInterruptFlag = true; }

uint8_t currentPresetIndex = 0;
enum State { S_READY, S_RUNNING, S_DONE, S_INTERRUPTED };
State systemState = S_READY;

static uint32_t taskColors[MAX_TASKS] = {
  0x0099FFCC, 
  0x0066CCFF,  
  0x000000FF 
};

static inline uint16_t pixIdx(uint8_t row, uint8_t col) {
  return row * MATRIX_C + col;
}

static inline uint32_t makeColor(uint8_t r, uint8_t g, uint8_t b) {
  return gStrip.Color(r,g,b);
}

uint16_t renderDelayMs = 300;

static void matrixClearAll() {
  for (uint16_t i = 0 ; i < NUM_PIXELS ; i++) {
    gStrip.setPixelColor(i, 0);
  }
  gStrip.show();
}

static void setPixelForTask(uint8_t row, uint8_t col, int8_t who){
  if (col >= MATRIX_C) return;
  if (who < 0 || who == 255) return;
  uint32_t colv;
  if (who < MAX_TASKS) {
    uint32_t v = taskColors[who];
    uint8_t r = (v >> 16) & 0xFF;
    uint8_t g = (v >> 8)  & 0xFF;
    uint8_t b = v & 0xFF;
    colv = makeColor(r,g,b);
  } else {
    colv = 0;
  }
  gStrip.setPixelColor(pixIdx(row,col), colv);
  gStrip.show();
  delay(renderDelayMs);
}

static void showDeadlineMarkers(uint8_t row, const Trace &tr) {
  const uint8_t base = MATRIX_C - MAX_TASKS;
  for (uint8_t t = 0; t < MAX_TASKS; t++) {
    uint16_t c = base + t;
    uint32_t col = tr.deadlineMiss[t] 
                     ? makeColor(255, 0, 0)   
                     : makeColor(0, 255, 0);  
    gStrip.setPixelColor(pixIdx(row, c), col);
  }
  gStrip.show();
}

static void showFinalStatus(uint8_t row, const Trace &tr) {
  // uint16_t c = MATRIX_C - 1;
  // bool anyMiss = false;
  // for (uint8_t i = 0; i < MAX_TASKS; i++) {
  //   if (tr.deadlineMiss[i]) {
  //     anyMiss = true;
  //     break;
  //   }
  (void)row;
  (void)tr;
//   }

//   if (anyMiss) {
//     gStrip.setPixelColor(pixIdx(row, c), makeColor(255, 0, 0));  
//   } else {
//     gStrip.setPixelColor(pixIdx(row, c), makeColor(0, 255, 0));   
//   }
//   gStrip.show();
  }

static void interruptFlashEffect() {
  const uint32_t color = makeColor(0, 255, 255);
  const uint8_t blinkCount = 3;
  const uint16_t delayMs = 300;

  for (uint8_t k = 0; k < blinkCount; k++) {
    matrixClearAll();
    for (uint8_t i = 0; i < 6; i++) {
      uint8_t baseCol = i * 5;
      gStrip.setPixelColor(pixIdx(0, baseCol), color);
      gStrip.setPixelColor(pixIdx(1, baseCol + 1), color);
      gStrip.setPixelColor(pixIdx(2, baseCol + 2), color);
      gStrip.setPixelColor(pixIdx(2, baseCol), color);
      gStrip.setPixelColor(pixIdx(0, baseCol + 2), color);
    }
    gStrip.show();
    delay(delayMs);

    matrixClearAll();
    gStrip.show();
    delay(delayMs);
  }

  matrixClearAll();
  gStrip.show();
}

static void lcdShowReady() {
  gLcd.clear();
  gLcd.setCursor(0,0);
  gLcd.print("Task Set: ");
  gLcd.print(currentPresetIndex + 1);
  gLcd.setCursor(0,1);
  gLcd.print("State: Ready   ");
}

static void lcdShowAlgo(const char* s) {
  gLcd.clear();
  gLcd.setCursor(0,0);
  gLcd.print("Task Set: ");
  gLcd.print(currentPresetIndex + 1);
  gLcd.setCursor(0,1); 
  gLcd.print("Algorithm: "); 
  gLcd.print(s);
}

static void lcdShowDone() {
  gLcd.clear();
  gLcd.setCursor(0,0); 
  gLcd.print("Task Set: "); 
  gLcd.print(currentPresetIndex + 1);
  gLcd.setCursor(0,1); 
  gLcd.print("State: Done    ");
}

static void lcdShowMissesBrief(const Trace &tr) {
    bool anyMiss = false;
    String missText = "Miss: ";

    for (uint8_t i = 0; i < MAX_TASKS; i++) {
        if (tr.deadlineMiss[i]) {
            anyMiss = true;
            missText += "t";
            missText += (i + 1);
            missText += " ";
        }
    }

    if (!anyMiss) missText = "Miss: None ";

    gLcd.setCursor(0, 1);
    gLcd.print("                ");
    gLcd.setCursor(0, 1);
    gLcd.print(missText);
    delay(600);
}

static uint8_t renderRowNow = 0;
static bool liveRenderEnabled = false;
static const uint8_t algoRow[MAX_ALGOS] = {0, 2, 4, 6, 8};

void renderColumnTick(uint8_t col, int8_t who) {
  if (!liveRenderEnabled) return;
  if (gInterruptFlag) return;
  if (col >= MATRIX_C) return;
  if (who >= 0 && who != 255) {
    setPixelForTask(renderRowNow, col, who);
  }
}

static uint8_t computeHorizon(const TaskSet &ts) {
  uint8_t sum = 0;
  for (uint8_t i = 0; i < ts.count; i++) sum += ts.tasks[i].duration;
  uint8_t h = sum + 8;
  if (h > MATRIX_C) h = MATRIX_C;
  return h;
}

void schedule_FCFS(const TaskSet &ts, Trace &out) {
  traceInit(out);
  const uint8_t TMAX = computeHorizon(ts);

  uint8_t rem[MAX_TASKS]; for (uint8_t i=0;i<ts.count;i++) rem[i]=ts.tasks[i].duration;
  uint8_t done[MAX_TASKS]; memset(done,0,sizeof(done));

  int8_t running = -1;
  uint8_t t = 0;
  while (t < TMAX) {
    if (gInterruptFlag) break;

    if (running < 0) {
      int8_t pick = -1; uint8_t bestA = 255;
      for (uint8_t i=0;i<ts.count;i++){
        if (!done[i] && rem[i]>0 && ts.tasks[i].arrival <= t) {
          if (ts.tasks[i].arrival < bestA) { bestA = ts.tasks[i].arrival; pick = i; }
        }
      }
      running = pick;
    }

    if (running >= 0) {
      out.whoAtTime[t] = running;
      renderColumnTick(t, running);
      if (--rem[running] == 0) {
        done[running] = 1;
        if ((t+1) > ts.tasks[running].deadline) out.deadlineMiss[running] = true;
        running = -1;
      }
    }
    bool allDone=true; for (uint8_t i=0;i<ts.count;i++) if(!done[i]){ allDone=false; break; }
    t++; if (allDone) break;
  }
  out.usedCols = t;
}

void schedule_SJF(const TaskSet &ts, Trace &out) {
  traceInit(out);
  const uint8_t TMAX = computeHorizon(ts);

  uint8_t rem[MAX_TASKS]; for (uint8_t i=0;i<ts.count;i++) rem[i]=ts.tasks[i].duration;
  uint8_t done[MAX_TASKS]; memset(done,0,sizeof(done));
  
  int8_t running=-1; uint8_t t=0;
  while (t < TMAX) {
    if (gInterruptFlag) break;

    if (running < 0) {
      int8_t pick=-1; uint8_t bestDur=255;
      for (uint8_t i=0;i<ts.count;i++){
        if (!done[i] && rem[i]>0 && ts.tasks[i].arrival <= t) {
          if (rem[i] < bestDur) { bestDur = rem[i]; pick = i; }
        }
      }
      running = pick;
    }

    if (running >= 0) {
      out.whoAtTime[t] = running;
      renderColumnTick(t, running);
      if (--rem[running] == 0) {
        done[running]=1;
        if ((t+1) > ts.tasks[running].deadline) out.deadlineMiss[running] = true;
        running = -1;
      }
    }
    bool allDone=true; for (uint8_t i=0;i<ts.count;i++) if(!done[i]){ allDone=false; break; }
    t++; if(allDone) break;
  }
  out.usedCols = t;
}

void schedule_EDF(const TaskSet &ts, Trace &out) {
  traceInit(out);
  const uint8_t TMAX = computeHorizon(ts);
  uint8_t rem[MAX_TASKS]; for (uint8_t i=0;i<ts.count;i++) rem[i] = ts.tasks[i].duration;
  uint8_t finish[MAX_TASKS]; for (uint8_t i=0;i<ts.count;i++) finish[i] = 255;

  uint8_t t = 0;
  while (t < TMAX) {
    if (gInterruptFlag) break;

    int8_t pick = -1; uint8_t bestDL = 255;
    for (uint8_t i=0;i<ts.count;i++){
      if (rem[i] > 0 && ts.tasks[i].arrival <= t) {
        if (ts.tasks[i].deadline < bestDL) { bestDL = ts.tasks[i].deadline; pick = i; }
      }
    }

    if (pick >= 0) {
      out.whoAtTime[t] = pick;
      renderColumnTick(t, pick);
      if (--rem[pick] == 0) finish[pick] = t+1;
    }

    bool allDone = true; for (uint8_t i=0;i<ts.count;i++) if (rem[i] > 0) { allDone=false; break; }
    t++; if (allDone) break;
  }

  for (uint8_t i=0;i<ts.count;i++) if (finish[i] != 255 && finish[i] > ts.tasks[i].deadline) out.deadlineMiss[i] = true;
  out.usedCols = t;
}

void schedule_RR2(const TaskSet &ts, Trace &out) {
  traceInit(out);
  const uint8_t TMAX = computeHorizon(ts);
  uint8_t rem[MAX_TASKS]; 
  for (uint8_t i=0;i<ts.count;i++) rem[i] = ts.tasks[i].duration;
  uint8_t finish[MAX_TASKS]; 
  for (uint8_t i=0;i<ts.count;i++) finish[i]=255;

  const uint8_t quantum = 2;
  uint8_t Q[16]; uint8_t qh=0, qt=0, qsz=0;
  auto push = [&](uint8_t v){ Q[qt]=v; qt=(qt+1)%16; qsz++; };
  auto pop  = [&]()->int { if (!qsz) return -1; uint8_t v = Q[qh]; qh=(qh+1)%16; qsz--; return (int)v; };
  auto inQ = [&](uint8_t v)->bool { for (uint8_t k=0;k<qsz;k++){ uint8_t p=(qh+k)%16; if (Q[p]==v) return true;} return false; };

  int running = -1; 
  uint8_t slice = 0; 
  uint8_t t = 0;

  bool   shouldRequeue = false;
  uint8_t requeueTask  = 0;

  while (t < TMAX) {
    if (gInterruptFlag) break;

    for (uint8_t i=0;i<ts.count;i++)
      if (ts.tasks[i].arrival == t && rem[i]>0 && !inQ(i)) 
        push(i);

    if (shouldRequeue) {
      if (rem[requeueTask] > 0 && !inQ(requeueTask))
        push(requeueTask);
      shouldRequeue = false;
    }

    if (running < 0) { 
      running = pop(); 
      slice = 0; 
    }

    if (running >= 0) {
      out.whoAtTime[t] = running;
      renderColumnTick(t, running);

      if (--rem[running] == 0) {
        finish[running] = t+1;
        running = -1;
        slice = 0;
      } 
      else if (++slice == quantum) {
        shouldRequeue = true;
        requeueTask   = running;
        running = -1;
      }
    }

    bool allDone=true; 
    for (uint8_t i=0;i<ts.count;i++) 
      if (rem[i]>0){ allDone=false; break; }

    t++; 
    if (allDone) break;
  }

  for (uint8_t i=0;i<ts.count;i++) 
    if (finish[i]!=255 && finish[i] > ts.tasks[i].deadline) 
      out.deadlineMiss[i] = true;

  out.usedCols = t;
}

void schedule_PRIO(const TaskSet &ts, Trace &out) {
  traceInit(out);

  const uint8_t TMAX = computeHorizon(ts);

  uint8_t rem[MAX_TASKS];
  uint8_t finish[MAX_TASKS];
  for (uint8_t i = 0; i < ts.count; i++) {
    rem[i] = ts.tasks[i].duration;
    finish[i] = 255;
  }

  int8_t running = -1;

  for (uint8_t t = 0; t < TMAX; t++) {
    if (gInterruptFlag) break;

    int8_t pick = -1;
    uint8_t bestPr = 255;
    uint8_t bestArrival = 255;

    for (uint8_t i = 0; i < ts.count; i++) {
      if (rem[i] > 0 && ts.tasks[i].arrival <= t) {
        if (ts.tasks[i].priority < bestPr ||
           (ts.tasks[i].priority == bestPr && ts.tasks[i].arrival < bestArrival)) {
          bestPr = ts.tasks[i].priority;
          bestArrival = ts.tasks[i].arrival;
          pick = i;
        }
      }
    }

    if (pick != -1 && pick != running) {
      running = pick;
    }

    if (running >= 0) {
      out.whoAtTime[t] = running;
      renderColumnTick(t, running);

      rem[running]--;
      if (rem[running] == 0) {
        finish[running] = t + 1;
        running = -1;
      }
    }
  }

  for (uint8_t i = 0; i < ts.count; i++) {
    if (finish[i] != 255 && finish[i] > ts.tasks[i].deadline)
      out.deadlineMiss[i] = true;
  }
}
static void drawSeparatorLine() {
  uint8_t col = 15;
  for (uint8_t r = 0; r < MATRIX_R; r++) {
    gStrip.setPixelColor(pixIdx(r, col), makeColor(255,255,255));
  }
  gStrip.show();
}
void executeAllSchedulers(const TaskSet &ts) {
  drawSeparatorLine();
  if (gInterruptFlag) return;

  for (uint8_t i=0;i<MAX_ALGOS;i++) traceInit(results[i]);

  // FCFS
  lcdShowAlgo("FCFS");
  renderRowNow = algoRow[A_FCFS];
  liveRenderEnabled = true;
  schedule_FCFS(ts, results[A_FCFS]);
  liveRenderEnabled = false;
  lcdShowMissesBrief(results[A_FCFS]);
  showDeadlineMarkers(renderRowNow, results[A_FCFS]);
  showFinalStatus(renderRowNow, results[A_FCFS]);
  if (gInterruptFlag) return;

  // SJF
  lcdShowAlgo("SJF");
  renderRowNow = algoRow[A_SJF];
  liveRenderEnabled = true;
  schedule_SJF(ts, results[A_SJF]);
  liveRenderEnabled = false;
  lcdShowMissesBrief(results[A_SJF]);
  showDeadlineMarkers(renderRowNow, results[A_SJF]);
  showFinalStatus(renderRowNow, results[A_SJF]);
  if (gInterruptFlag) return;

  // EDF
  lcdShowAlgo("EDF");
  renderRowNow = algoRow[A_EDF];
  liveRenderEnabled = true;
  schedule_EDF(ts, results[A_EDF]);
  liveRenderEnabled = false;
  lcdShowMissesBrief(results[A_EDF]);
  showDeadlineMarkers(renderRowNow, results[A_EDF]);
  showFinalStatus(renderRowNow, results[A_EDF]);
  if (gInterruptFlag) return;

  // RR2
  lcdShowAlgo("RR2");
  renderRowNow = algoRow[A_RR2];
  liveRenderEnabled = true;
  schedule_RR2(ts, results[A_RR2]);
  liveRenderEnabled = false;
  lcdShowMissesBrief(results[A_RR2]);
  showDeadlineMarkers(renderRowNow, results[A_RR2]);
  showFinalStatus(renderRowNow, results[A_RR2]);
  if (gInterruptFlag) return;

  // PRIO
  lcdShowAlgo("PRIO");
  renderRowNow = algoRow[A_PRIO];
  liveRenderEnabled = true;
  schedule_PRIO(ts, results[A_PRIO]);
  liveRenderEnabled = false;
  lcdShowMissesBrief(results[A_PRIO]);
  showDeadlineMarkers(renderRowNow, results[A_PRIO]);
  showFinalStatus(renderRowNow, results[A_PRIO]);
  if (gInterruptFlag) return;

  lcdShowDone();
}

void setup() {
  pinMode(PIN_BTN_START, INPUT_PULLUP);
  pinMode(PIN_BTN_NEXT,  INPUT_PULLUP);
  pinMode(PIN_BTN_INT,   INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_BTN_INT), onInterrupt, FALLING);

  gStrip.begin();
  gStrip.setBrightness(150);
  gStrip.show();

  gLcd.begin(16,2);

  matrixClearAll();
  lcdShowReady();
}

void loop() {
  static uint32_t lastIntTs = 0, lastStartTs = 0, lastNextTs = 0;

  if (gInterruptFlag) {
    if (millis() - lastIntTs > 150) {
      lastIntTs = millis();
      interruptFlashEffect();
      matrixClearAll();
      gLcd.clear();
      gLcd.setCursor(0,0); gLcd.print("Set "); gLcd.print(currentPresetIndex + 1);
      gLcd.setCursor(0,1); gLcd.print("Interrupted    ");
      systemState = S_READY;
    }
    gInterruptFlag = false;
    return;
  }

  if (digitalRead(PIN_BTN_START) == LOW && millis() - lastStartTs > 200) {
    lastStartTs = millis();
    if (systemState == S_READY || systemState == S_DONE) {
      matrixClearAll();
      systemState = S_RUNNING;
      executeAllSchedulers(PRESETS[currentPresetIndex]);
      if (!gInterruptFlag) {
        systemState = S_DONE;
        lcdShowDone();
      }
    }
  }

  if (digitalRead(PIN_BTN_NEXT) == LOW && millis() - lastNextTs > 1000) {
    lastNextTs = millis();
    if (systemState == S_READY) {
      currentPresetIndex = (currentPresetIndex + 1) % NUM_PRESETS;
      matrixClearAll();
      lcdShowReady();
    } else if (systemState == S_DONE) {
      currentPresetIndex = (currentPresetIndex + 1) % NUM_PRESETS;
      matrixClearAll();
      lcdShowReady();
      systemState = S_RUNNING;
      executeAllSchedulers(PRESETS[currentPresetIndex]);
      if (!gInterruptFlag) {
        systemState = S_DONE;
        lcdShowDone();
      }
    }
  }
}