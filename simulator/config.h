#pragma once

// Engine model
const float MAX_ACCEL_RPM_PER_S  = 3000.0f;
// RPM drop rate at no throttle
const float ENGINE_BRAKE_RPM_PER_S = 1500.0f;
const float THROTTLE_DEADZONE = 0.02f;

// Timing
const unsigned long DEBOUNCE_MS = 30;

// Potentiometer 
const int ADC_MAX = 1023;
