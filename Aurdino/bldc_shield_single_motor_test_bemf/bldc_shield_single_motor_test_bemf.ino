#include "TLE9879_Group.h"

TLE9879_Group *shields;

void setup()
{
    shields = new TLE9879_Group(1);

    // Set BEMF Mode
    shields->setMode(BEMF);

    // --- YOUR MOTOR PARAMETERS ---
    shields->setParameter(FOC_POLE_PAIRS, 11,     BOARD1);
    shields->setParameter(FOC_R_PHASE,    2.7,    BOARD1); // Ohm
    shields->setParameter(FOC_L_PHASE,    0.0022,  BOARD1); // Henry
    // shields->setParameter(FOC_NOM_CUR,    0.3,    BOARD1); // Amps ← NEW

    // Set Target Speed (safe start)
    shields->setMotorSpeed(500);

    // Start Motor
    shields->setMotorMode(START_MOTOR);
    delay(5000);
		shields->setMotorMode(STOP_MOTOR);
}

void loop(){}