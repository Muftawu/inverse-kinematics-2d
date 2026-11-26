#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define FPS 60
#define WIDTH 1000
#define HEIGHT 800
#define ARM_THICKNESS 8
#define CENTER_OFFSET_Y 1.5
#define DEFAULT_LINE_ORIENTATION "upperArm_in_lowerArm_in"

#define UPPER_ARM_LEN 200
#define LOWER_ARM_LEN 200
#define JOINT_RADIUS 10
#define JOINT_COLOR WHITE
#define DEFAULT_FONT_SIZE 20

#define DEFAULT_SHOULDER_ANGLE 315.0f
#define DEFAULT_ELBOW_ANGLE 0.0f

const Vector2 CENTER = (Vector2){(int)(WIDTH * 0.5), (int)(0.8 * HEIGHT)};

typedef struct Arm {
  float length;
  Vector2 start;
  Vector2 end;
  Color color;
} Arm;

typedef struct Joint {
  float angle;
  Vector2 position;
} Joint;

typedef struct Robot {
  struct Arm upperArm;
  struct Arm lowerArm;
  struct Joint shoulder;
  struct Joint elbow;
  Vector2 base;
} Robot;

typedef struct State {
  int armThickness;
  Vector2 target;
  int jointRadius;
  Color jointColor;
  float shoulderAngle;
  float elbowAngle;
} State;

typedef struct WorkspaceBoundaryState {
  Color color;
  int dotCount;
  int dotRadius;
} WorkspaceBoundaryState;

void _drawScreenText(Robot robot, State state) {
  const char *shoulderPos =
      TextFormat("Shoulder: (%.2f, %.2f)\n", robot.shoulder.position.x,
                 robot.shoulder.position.y);
  const char *elbowPos = TextFormat(
      "Elbow: (%.2f, %.2f)\n", robot.elbow.position.x, robot.elbow.position.y);
  const char *target =
      TextFormat("Target: (%.2f, %.2f)\n", state.target.x, state.target.y);

  DrawText(shoulderPos, 0.05 * WIDTH, 0.05 * HEIGHT, DEFAULT_FONT_SIZE,
           RAYWHITE);
  DrawText(elbowPos, 0.05 * WIDTH, 0.10 * HEIGHT, DEFAULT_FONT_SIZE, RAYWHITE);
  DrawText(target, 0.05 * WIDTH, 0.15 * HEIGHT, DEFAULT_FONT_SIZE, RAYWHITE);
}

void _drawWorkspaceBoundary(Robot robot, WorkspaceBoundaryState wstate) {
  if (wstate.dotCount <= 0)
    return;

  float angleStep = (2.0f * PI) / (float)wstate.dotCount;
  float radius = robot.upperArm.length + robot.lowerArm.length;

  for (int i = 0; i < wstate.dotCount; i++) {
    float angle = i * angleStep;
    Vector2 dotPos = {robot.base.x + cosf(angle) * radius,
                      robot.base.y + sinf(angle) * radius};
    DrawCircleV(dotPos, wstate.dotRadius, wstate.color);
  }
}

void _drawDefaultRobot(Robot robot, State state) {
  // arms
  DrawLineEx(robot.upperArm.start, robot.upperArm.end, state.armThickness,
             robot.upperArm.color);
  DrawLineEx(robot.lowerArm.start, robot.lowerArm.end, state.armThickness,
             robot.lowerArm.color);

  // joints (check on joints later)
  DrawCircle(robot.elbow.position.x, robot.elbow.position.y, state.jointRadius,
             state.jointColor);
  DrawCircle(robot.shoulder.position.x, robot.shoulder.position.y,
             state.jointRadius, state.jointColor);
  DrawLine(robot.shoulder.position.x - 100, CENTER.y, CENTER.x + 100, CENTER.y,
           WHITE);

  // target
  DrawCircle(state.target.x, state.target.y, 10, BROWN);
}

float _computeDistance(Vector2 start, Vector2 end) {
  float xdist = end.x - start.x;
  float ydist = end.y - start.y;
  float lensum = (xdist * xdist) + (ydist * ydist);
  return sqrtf(lensum);
}

float _computeGradient(Vector2 start, Vector2 end) {
  return (end.y - start.y) / (end.x - start.x);
}

void _drawNewRobotPath(Robot robot, State state) {

  // assert target is within boundary
  int robotFullArmLength = (int)(robot.upperArm.length + robot.lowerArm.length);
  float targetArmLen = _computeDistance(robot.base, state.target);

  if ((int)targetArmLen < robotFullArmLength) {

    // draw line from target to elbow
    DrawLineEx(state.target, robot.elbow.position, state.armThickness, ORANGE);

    // draw line from target to base (shoulder)
    DrawLineEx(state.target, robot.base, state.armThickness, ORANGE);

    // step 4: draw line from shoulder to elbow
    DrawLineEx(robot.base, robot.elbow.position, state.armThickness, ORANGE);

    // compute new arm lengths
    // clang-format off
    DrawText("T", state.target.x, state.target.y, 1.5 * DEFAULT_FONT_SIZE, RAYWHITE);
    DrawText("E", robot.elbow.position.x, robot.elbow.position.y, 1.5 * DEFAULT_FONT_SIZE, RAYWHITE);
    DrawText("S", robot.shoulder.position.x, robot.shoulder.position.y, 1.5 * DEFAULT_FONT_SIZE, RAYWHITE);

    // 5. compute lengths
    float te_len = _computeDistance(state.target, robot.elbow.position);
    float ts_len = _computeDistance(state.target, robot.shoulder.position);
    float es_len = _computeDistance(robot.elbow.position, robot.shoulder.position);

    // compute location to display arm length
    float grad_te = _computeGradient(state.target, robot.elbow.position);
    float grad_ts = _computeGradient(state.target, robot.shoulder.position);
    float grad_es = _computeGradient(robot.elbow.position, robot.shoulder.position);
    // clang-format on

    printf("grad_te: %f \n", grad_te);
    printf("grad_ts: %f \n", grad_ts);
    printf("grad_es: %f \n", grad_es);
    printf("\n");

    float mutliplier = 0.25;

    // test text drawing angle
    DrawText(TextFormat("%f", te_len),
             state.target.x + (state.target.x * grad_te * mutliplier),
             state.target.y + (state.target.y * grad_te * mutliplier),
             DEFAULT_FONT_SIZE, RAYWHITE);
    DrawText(TextFormat("%f", ts_len),
             state.target.x + (state.target.x * grad_ts * mutliplier),
             state.target.y + (state.target.y * grad_ts * mutliplier),
             DEFAULT_FONT_SIZE, RAYWHITE);
    DrawText(TextFormat("%f", es_len),
             robot.elbow.position.x +
                 (robot.elbow.position.x * grad_es * mutliplier),
             robot.elbow.position.y +
                 (robot.elbow.position.y * grad_es * mutliplier),
             DEFAULT_FONT_SIZE, RAYWHITE);

  } else {
    DrawText("Target out of bounds", 0.75 * WIDTH, 0.02 * HEIGHT,
             DEFAULT_FONT_SIZE, RED);
  }
}

int main() {

  InitWindow(WIDTH, HEIGHT, "2D Inverse Kinematics");
  SetTargetFPS(FPS);

  Robot robot;
  Joint elbow;
  Joint shoulder = (Joint){.position = (Vector2)CENTER};
  WorkspaceBoundaryState workspaceBoundaryState = (WorkspaceBoundaryState){
      .color = RAYWHITE, .dotRadius = 4, .dotCount = 80};

  State state = (State){
      .armThickness = 8,
      .target = (Vector2){350, 300},
      .jointColor = RAYWHITE,
      .shoulderAngle = DEFAULT_SHOULDER_ANGLE * DEG2RAD,
      .elbowAngle = DEFAULT_ELBOW_ANGLE * DEG2RAD,
  };

  Arm upperArm = (Arm){
      .length = UPPER_ARM_LEN,
      .start = CENTER,
      .end = (Vector2){CENTER.x + cosf(state.shoulderAngle) * UPPER_ARM_LEN,
                       CENTER.y + sinf(state.shoulderAngle) * UPPER_ARM_LEN},
      .color = GREEN,
  };

  Arm lowerArm = (Arm){
      .length = LOWER_ARM_LEN,
      .start = upperArm.end,
      .end =
          (Vector2){lowerArm.start.x + cosf(state.elbowAngle) * LOWER_ARM_LEN,
                    lowerArm.start.y + sinf(state.elbowAngle) * LOWER_ARM_LEN},
      .color = GREEN,
  };

  robot.base = CENTER;
  robot.upperArm = upperArm;
  robot.lowerArm = lowerArm;
  robot.shoulder = shoulder;
  robot.elbow = (Joint){.position = (Vector2)robot.upperArm.end};

  while (!WindowShouldClose()) {
    ClearBackground(BLACK);
    BeginDrawing();

    _drawScreenText(robot, state);

    _drawWorkspaceBoundary(robot, workspaceBoundaryState);

    _drawDefaultRobot(robot, state);

    _drawNewRobotPath(robot, state);

    EndDrawing();
  }

  CloseWindow();
}
