const int STEP_PIN = 2;
const int DIR_PIN  = 3;

// -----------------------------
// MACHINE CALIBRATION
// -----------------------------

// DM542 = 2000 pulses/rev
// 1605 ballscrew = 5 mm/rev
// 2000 / 5 = 400 pulses/mm
const float STEPS_PER_MM = 400.0;

// Your experimentally verified travel
float travelMM = 200.0;

// Change these two if direction is backwards
const int DIR_DOWN = HIGH;
const int DIR_UP   = LOW;


// -----------------------------
// POSITION TRACKING
// -----------------------------

long currentSteps = 0;
bool calibrated = false;


// -----------------------------
// TEST TRACKING
// -----------------------------

bool testActive = false;
long testZeroSteps = 0;
unsigned long testStartTime = 0;

// Output live test data every 100 ms
const unsigned long REPORT_INTERVAL = 100;


// -----------------------------
// MOTION CONTROL
// -----------------------------

bool motionActive = false;
bool stopRequested = false;
bool endTestRequested = false;

String motionSerialBuffer = "";


// =====================================================
// LIVE DATA
// =====================================================

void printLiveData() {

  if (!testActive) {
    return;
  }

  float positionMM =
      currentSteps / STEPS_PER_MM;

  float displacementMM =
      (currentSteps - testZeroSteps) / STEPS_PER_MM;

  float percent =
      (positionMM / travelMM) * 100.0;

  float timeSeconds =
      (millis() - testStartTime) / 1000.0;

  // CSV format:
  // time, absolute position, test displacement, percentage

  Serial.print(timeSeconds, 3);
  Serial.print(",");

  Serial.print(positionMM, 3);
  Serial.print(",");

  Serial.print(displacementMM, 3);
  Serial.print(",");

  Serial.println(percent, 2);
}


// =====================================================
// END TEST
// =====================================================

void endTest() {

  if (!testActive) {
    Serial.println("ERROR: No test is currently active.");
    return;
  }

  // Print one final data point
  printLiveData();

  float finalPositionMM =
      currentSteps / STEPS_PER_MM;

  float finalDisplacementMM =
      (currentSteps - testZeroSteps) / STEPS_PER_MM;

  float duration =
      (millis() - testStartTime) / 1000.0;

  Serial.println();
  Serial.println("===== TEST ENDED =====");

  Serial.print("Duration: ");
  Serial.print(duration, 3);
  Serial.println(" s");

  Serial.print("Final stage position: ");
  Serial.print(finalPositionMM, 3);
  Serial.println(" mm");

  Serial.print("Final displacement: ");
  Serial.print(finalDisplacementMM, 3);
  Serial.println(" mm");

  Serial.println("======================");
  Serial.println();

  testActive = false;
}


// =====================================================
// CHECK FOR STOP WHILE MOTOR IS MOVING
// =====================================================

void checkForMotionCommand() {

  while (Serial.available()) {

    char c = Serial.read();

    // Ignore carriage return
    if (c == '\r') {
      continue;
    }

    if (c == '\n') {

      motionSerialBuffer.trim();

      String command = motionSerialBuffer;
      command.toUpperCase();

      if (command == "STOP") {

        stopRequested = true;

      }

      else if (command == "END_TEST") {

        stopRequested = true;
        endTestRequested = true;

      }

      else if (command.length() > 0) {

        Serial.println();
        Serial.println(
          "Stage is moving. Use STOP or END_TEST."
        );
      }

      motionSerialBuffer = "";
    }

    else {

      // Prevent the String from growing indefinitely
      if (motionSerialBuffer.length() < 50) {
        motionSerialBuffer += c;
      }
    }
  }
}


// =====================================================
// MOVE MOTOR
// =====================================================

void moveRelativeSteps(long deltaSteps, float speedMMs) {

  if (deltaSteps == 0) {
    return;
  }

  if (speedMMs < 0.1) {
    speedMMs = 0.1;
  }

  // Conservative initial speed limit
  if (speedMMs > 10.0) {
    speedMMs = 10.0;
    Serial.println("Speed limited to 10 mm/s.");
  }

  bool movingDown = deltaSteps > 0;

  digitalWrite(
    DIR_PIN,
    movingDown ? DIR_DOWN : DIR_UP
  );

  delayMicroseconds(20);

  long numberOfSteps;

  if (deltaSteps > 0) {
    numberOfSteps = deltaSteps;
  } else {
    numberOfSteps = -deltaSteps;
  }

  int stepDirection =
      movingDown ? 1 : -1;

  float stepsPerSecond =
      speedMMs * STEPS_PER_MM;

  unsigned long halfPeriod =
      (unsigned long)(500000.0 / stepsPerSecond);

  if (halfPeriod < 10) {
    halfPeriod = 10;
  }

  stopRequested = false;
  endTestRequested = false;
  motionActive = true;

  unsigned long lastReport = millis();

  for (long i = 0; i < numberOfSteps; i++) {

    // Check the Serial Monitor BEFORE every step
    checkForMotionCommand();

    if (stopRequested) {
      break;
    }

    // Active-low pulse
    digitalWrite(STEP_PIN, LOW);
    delayMicroseconds(halfPeriod);

    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(halfPeriod);

    // Update position after every physical command step
    currentSteps += stepDirection;


    // Send test data approximately 10 times per second
    if (testActive &&
        millis() - lastReport >= REPORT_INTERVAL) {

      printLiveData();
      lastReport = millis();
    }
  }

  motionActive = false;

  // Final data point at stopped/completed position
  if (testActive) {
    printLiveData();
  }

  if (stopRequested) {

    Serial.println();
    Serial.println("*** MOTION STOPPED ***");

    Serial.print("Current position: ");
    Serial.print(currentSteps / STEPS_PER_MM, 3);
    Serial.println(" mm");

    if (testActive) {

      Serial.print("Test displacement: ");
      Serial.print(
        (currentSteps - testZeroSteps) / STEPS_PER_MM,
        3
      );
      Serial.println(" mm");
    }

    Serial.println();
  }

  if (endTestRequested) {
    endTest();
  }
}


// =====================================================
// STATUS
// =====================================================

void printStatus() {

  Serial.println();
  Serial.println("----- STATUS -----");

  Serial.print("Calibrated: ");
  Serial.println(calibrated ? "YES" : "NO");

  Serial.print("Travel: ");
  Serial.print(travelMM, 2);
  Serial.println(" mm");

  if (calibrated) {

    float positionMM =
        currentSteps / STEPS_PER_MM;

    float percent =
        (positionMM / travelMM) * 100.0;

    Serial.print("Stage position: ");
    Serial.print(positionMM, 3);
    Serial.println(" mm");

    Serial.print("Stage position: ");
    Serial.print(percent, 2);
    Serial.println("%");
  }

  Serial.print("Test active: ");
  Serial.println(testActive ? "YES" : "NO");

  if (testActive) {

    float displacementMM =
        (currentSteps - testZeroSteps) / STEPS_PER_MM;

    Serial.print("Test displacement: ");
    Serial.print(displacementMM, 3);
    Serial.println(" mm");
  }

  Serial.println("------------------");
  Serial.println();
}


// =====================================================
// HELP
// =====================================================

void printHelp() {

  Serial.println();
  Serial.println("LINEAR STAGE CONTROLLER");
  Serial.println("=======================");
  Serial.println();

  Serial.println("SET_HOME");
  Serial.println("  Define current position as stage home (0 mm)");
  Serial.println();

  Serial.println("HOME speed");
  Serial.println("  Return to stage home");
  Serial.println("  Example: HOME 2");
  Serial.println();

  Serial.println("GOTO percent speed");
  Serial.println("  Move to an absolute stage position");
  Serial.println("  Example: GOTO 50 2");
  Serial.println();

  Serial.println("JOG mm speed");
  Serial.println("  Relative movement");
  Serial.println("  Example: JOG 10 1");
  Serial.println("  Example: JOG -10 1");
  Serial.println();

  Serial.println("START_TEST");
  Serial.println("  Start a test and set current position");
  Serial.println("  as sample displacement = 0 mm");
  Serial.println();

  Serial.println("STOP");
  Serial.println("  Stop current motion immediately");
  Serial.println("  Test remains active");
  Serial.println();

  Serial.println("END_TEST");
  Serial.println("  Stop motion and finish current test");
  Serial.println();

  Serial.println("STATUS");
  Serial.println("  Show current stage/test information");
  Serial.println();

  Serial.println("SET_TRAVEL mm");
  Serial.println("  Set usable stage travel");
  Serial.println("  Example: SET_TRAVEL 200");
  Serial.println();

  Serial.println("HELP");
  Serial.println();
}


// =====================================================
// PROCESS COMMANDS
// =====================================================

void processCommand(String input) {

  input.trim();

  if (input.length() == 0) {
    return;
  }

  String command;
  String arguments;

  int firstSpace = input.indexOf(' ');

  if (firstSpace == -1) {

    command = input;
    arguments = "";

  } else {

    command = input.substring(0, firstSpace);
    arguments = input.substring(firstSpace + 1);
    arguments.trim();
  }

  command.toUpperCase();


  // ---------------- SET_HOME ----------------

  if (command == "SET_HOME") {

    if (testActive) {
      Serial.println(
        "ERROR: Cannot change home during an active test."
      );
      return;
    }

    currentSteps = 0;
    calibrated = true;

    Serial.println();
    Serial.println("HOME SET.");
    Serial.println("Current position = 0 mm / 0%");

    printStatus();
    return;
  }


  // ---------------- HOME ----------------

  if (command == "HOME") {

    if (!calibrated) {
      Serial.println("ERROR: Use SET_HOME first.");
      return;
    }

    float speed = 2.0;

    if (arguments.length() > 0) {
      speed = arguments.toFloat();
    }

    if (speed <= 0) {
      Serial.println("ERROR: Invalid speed.");
      return;
    }

    Serial.println("Returning to HOME...");

    moveRelativeSteps(-currentSteps, speed);

    return;
  }


  // ---------------- GOTO ----------------

  if (command == "GOTO") {

    if (!calibrated) {
      Serial.println("ERROR: Use SET_HOME first.");
      return;
    }

    int space = arguments.indexOf(' ');

    if (space == -1) {
      Serial.println("Usage: GOTO percent speed");
      Serial.println("Example: GOTO 50 2");
      return;
    }

    float percent =
        arguments.substring(0, space).toFloat();

    float speed =
        arguments.substring(space + 1).toFloat();

    if (percent < 0 || percent > 100) {
      Serial.println(
        "ERROR: Percentage must be 0-100."
      );
      return;
    }

    if (speed <= 0) {
      Serial.println("ERROR: Invalid speed.");
      return;
    }

    long maximumSteps =
        (long)(travelMM * STEPS_PER_MM);

    long targetSteps =
        (long)((percent / 100.0) * maximumSteps);

    long difference =
        targetSteps - currentSteps;

    Serial.print("Moving to ");
    Serial.print(percent);
    Serial.print("% at ");
    Serial.print(speed);
    Serial.println(" mm/s");

    moveRelativeSteps(difference, speed);

    return;
  }


  // ---------------- JOG ----------------

  if (command == "JOG") {

    int space = arguments.indexOf(' ');

    if (space == -1) {
      Serial.println("Usage: JOG mm speed");
      return;
    }

    float distanceMM =
        arguments.substring(0, space).toFloat();

    float speed =
        arguments.substring(space + 1).toFloat();

    if (speed <= 0) {
      Serial.println("ERROR: Invalid speed.");
      return;
    }

    long deltaSteps =
        (long)(distanceMM * STEPS_PER_MM);

    // Software travel limits
    if (calibrated) {

      long futurePosition =
          currentSteps + deltaSteps;

      long maximumSteps =
          (long)(travelMM * STEPS_PER_MM);

      if (futurePosition < 0 ||
          futurePosition > maximumSteps) {

        Serial.println(
          "ERROR: Movement exceeds software travel limits."
        );

        return;
      }
    }

    moveRelativeSteps(deltaSteps, speed);

    return;
  }


  // ---------------- START_TEST ----------------

  if (command == "START_TEST") {

    if (!calibrated) {
      Serial.println(
        "ERROR: Stage must be calibrated first."
      );
      return;
    }

    if (testActive) {
      Serial.println(
        "ERROR: A test is already active."
      );
      return;
    }

    testZeroSteps = currentSteps;
    testStartTime = millis();
    testActive = true;

    Serial.println();
    Serial.println("===== TEST STARTED =====");

    Serial.print("Starting stage position: ");
    Serial.print(currentSteps / STEPS_PER_MM, 3);
    Serial.println(" mm");

    Serial.println();
    Serial.println(
      "time_s,position_mm,displacement_mm,position_percent"
    );

    printLiveData();

    return;
  }


  // ---------------- STOP ----------------

  if (command == "STOP") {

    // If we reach here, stage isn't currently
    // inside moveRelativeSteps().
    Serial.println("Stage is already stopped.");

    if (testActive) {
      Serial.println("Test remains active.");
    }

    return;
  }


  // ---------------- END_TEST ----------------

  if (command == "END_TEST") {

    endTest();
    return;
  }


  // ---------------- SET_TRAVEL ----------------

  if (command == "SET_TRAVEL") {

    if (testActive) {
      Serial.println(
        "ERROR: Cannot change travel during active test."
      );
      return;
    }

    float newTravel = arguments.toFloat();

    if (newTravel <= 0) {
      Serial.println("ERROR: Invalid travel.");
      return;
    }

    travelMM = newTravel;

    Serial.print("Travel set to ");
    Serial.print(travelMM);
    Serial.println(" mm");

    return;
  }


  // ---------------- STATUS ----------------

  if (command == "STATUS") {

    printStatus();
    return;
  }


  // ---------------- HELP ----------------

  if (command == "HELP") {

    printHelp();
    return;
  }


  Serial.println("Unknown command. Type HELP.");
}


// =====================================================
// SETUP
// =====================================================

void setup() {

  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);

  digitalWrite(STEP_PIN, HIGH);
  digitalWrite(DIR_PIN, HIGH);

  Serial.begin(115200);

  // Reduce delays when reading commands
  Serial.setTimeout(50);

  delay(1500);

  Serial.println();
  Serial.println("==============================");
  Serial.println("   LINEAR STAGE CONTROLLER");
  Serial.println("==============================");
  Serial.println();

  Serial.println("STEPS/MM = 400");
  Serial.println("TRAVEL = 200 mm");
  Serial.println();

  Serial.println("Stage is NOT calibrated.");
  Serial.println("Position stage, then type SET_HOME.");
  Serial.println();
  Serial.println("Type HELP for command list.");
}


// =====================================================
// MAIN LOOP
// =====================================================

void loop() {

  if (Serial.available()) {

    String input =
        Serial.readStringUntil('\n');

    processCommand(input);
  }
}