#pragma once

namespace DataService {
  struct IMUState {
    IMUState(float theta, float rate, float bias);
    IMUState();
    float theta;
    float rate;
    float bias;
  };

}