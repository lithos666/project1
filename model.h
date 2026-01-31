#pragma once
#include <cstdarg>
namespace Eloquent {
    namespace ML {
        namespace Port {
            class LogisticRegression {
                public:
                    /**
                    * Predict class for features vector
                    */
                    int predict(float *x) {
                        float votes[3] = { 3.823324591092 ,41.154947206442 ,-44.978271797535  };
                        votes[0] += dot(x,   0.030023432218  , 0.458778437254  , 0.047261510222  , 3.206601952022  , -3.828301463613  , 3.106726079615 );
                        votes[1] += dot(x,   0.511051832286  , -1.144865348048  , 0.345456421041  , -54.009944752331  , 4.557451757339  , -54.371580699286 );
                        votes[2] += dot(x,   -0.541075264505  , 0.686086910794  , -0.392717931263  , 50.803342800309  , -0.729150293726  , 51.264854619671 );
                        // return argmax of votes
                        uint8_t classIdx = 0;
                        float maxVotes = votes[0];

                        for (uint8_t i = 1; i < 3; i++) {
                            if (votes[i] > maxVotes) {
                                classIdx = i;
                                maxVotes = votes[i];
                            }
                        }

                        return classIdx;
                    }

                    /**
                    * Predict readable class name
                    */
                    const char* predictLabel(float *x) {
                        return idxToLabel(predict(x));
                    }

                    /**
                    * Convert class idx to readable name
                    */
                    const char* idxToLabel(uint8_t classIdx) {
                        switch (classIdx) {
                            case 0:
                            return "Alert";
                            case 1:
                            return "Level";
                            case 2:
                            return "Stop";
                            default:
                            return "Houston we have a problem";
                        }
                    }

                protected:
                    /**
                    * Compute dot product
                    */
                    float dot(float *x, ...) {
                        va_list w;
                        va_start(w, 6);
                        float dot = 0.0;

                        for (uint16_t i = 0; i < 6; i++) {
                            const float wi = va_arg(w, double);
                            dot += x[i] * wi;
                        }

                        return dot;
                    }
                };
            }
        }
    }