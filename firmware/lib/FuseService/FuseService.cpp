#include "FuseService.h"

using namespace FuseService;

IMUState::IMUState(float theta, float rate, float bias) : theta(theta), rate(rate), bias(bias) {}
IMUState::IMUState() : IMUState(0, 0, 0) {}