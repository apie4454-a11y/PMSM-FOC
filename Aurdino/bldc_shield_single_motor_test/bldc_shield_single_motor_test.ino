#include <TLE9879_Group.h>

#include <TLE9879_Group.h>

// Include the Shield library to your Arduino project
#include "TLE9879_Group.h"

// Declare Shield group object
TLE9879_Group *shields;

void setup()
{
  // Initialize the Shield group object with 1 Shield
  shields = new TLE9879_Group(1);
  
  // Sensorless BEMF mode (the TLE9879 runs its own commutation; not this project's FOC)
  shields->setMode(BEMF);
  
  // Configure GM3506 Motor Parameters for Board 1:
  shields->setParameter(FOC_POLE_PAIRS, 11, BOARD1);   // 11 pole pairs
  shields->setParameter(FOC_R_PHASE, 5.0, BOARD1);     // Phase resistance (5.0 ohms)
  shields->setParameter(FOC_L_PHASE, 0.002, BOARD1);   // Phase inductance (0.002 H)
  shields->setParameter(FOC_NOM_CUR, 0.9, BOARD1);     // Nominal current limit (0.9 A)
  shields->setParameter(FOC_MAX_SPEED, 300, BOARD1);   // Safe max speed limit for gimbal motor
  
  // Set a safe initial motor speed (RPM) - gimbal motors run best at lower speeds
  shields->setMotorSpeed(100);
  
  // Start the motor and let it run for 5 seconds, then stop
  shields->setMotorMode(START_MOTOR);
  delay(10000);
  shields->setMotorMode(STOP_MOTOR);
}

void loop()
{
}