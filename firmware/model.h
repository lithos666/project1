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
                        float votes[3] = { 3.155393010368 ,38.494878057233 ,-41.6502710676  };
                        votes[0] += dot(x,   0.458594469355  , 0.725040655515  , 0.05656043961  , 2.757070270478  , 2.058308639398  , 2.627224103448  , 0.413970553614  , -2.371300333602 );
                        votes[1] += dot(x,   -0.075629482452  , -1.495691603507  , 0.373000352105  , -49.567153965038  , -15.129892557863  , -49.899267184738  , -0.255217227212  , 10.76758030539 );
                        votes[2] += dot(x,   -0.382964986904  , 0.770650947992  , -0.429560791715  , 46.81008369456  , 13.071583918465  , 47.27204308129  , -0.158753326402  , -8.396279971789 );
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
                        va_start(w, x);
                        float dot = 0.0;

                        for (uint16_t i = 0; i < 8; i++) {
                            const float wi = va_arg(w, double);
                            dot += x[i] * wi;
                        }

                        return dot;
                    }
                };
            }
        }
    }