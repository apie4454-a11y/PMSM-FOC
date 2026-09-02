/*
 * File: Controllers_ca.h
 *
 * Abstract: Tests assumptions in the generated code.
 */

#ifndef CONTROLLERS_CA_H
#define CONTROLLERS_CA_H

/* preprocessor validation checks */
#include "Controllers_ca_preproc.h"
#include "coder_assumptions_hwimpl.h"

/* variables holding test results */
extern CA_HWImpl_TestResults CA_Controllers_HWRes;
extern CA_PWS_TestResults CA_Controllers_PWSRes;

/* variables holding "expected" and "actual" hardware implementation */
extern const CA_HWImpl CA_Controllers_ExpHW;
extern CA_HWImpl CA_Controllers_ActHW;

/* entry point function to run tests */
void Controllers_caRunTests(void);

#endif                                 /* CONTROLLERS_CA_H */
