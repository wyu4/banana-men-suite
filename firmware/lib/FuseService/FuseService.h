#pragma once

namespace FuseService {
  struct IMUState {
    IMUState(float theta, float rate, float bias);
    IMUState();
    float theta;
    float rate;
    float bias;
  };

}