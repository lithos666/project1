#pragma once
namespace Eloquent {
    namespace ML {
        namespace Port {
            class LogisticRegression {
            public:
                /**
                 * Predict class for features vector (expects 8 features)
                 */
                int predict(float *x) {
                    static const float biases[3] = { 3.155393010368f, 38.494878057233f, -41.6502710676f };
                    static const float weights[3][8] = {
                        { 0.458594469355f, 0.725040655515f, 0.05656043961f, 2.757070270478f, 2.058308639398f, 2.627224103448f, 0.413970553614f, -2.371300333602f },
                        { -0.075629482452f, -1.495691603507f, 0.373000352105f, -49.567153965038f, -15.129892557863f, -49.899267184738f, -0.255217227212f, 10.76758030539f },
                        { -0.382964986904f, 0.770650947992f, -0.429560791715f, 46.81008369456f, 13.071583918465f, 47.27204308129f, -0.158753326402f, -8.396279971789f }
                    };

                    float votes[3];
                    for (uint8_t i = 0; i < 3; i++) {
                        float v = biases[i];
                        for (uint8_t j = 0; j < 8; j++) {
                            v += x[j] * weights[i][j];
                        }
                        votes[i] = v;
                    }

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
                // kept for compatibility if needed
                float dot_fixed(const float *x, const float *w, uint16_t len) {
                    float d = 0.0f;
                    for (uint16_t i = 0; i < len; i++) d += x[i] * w[i];
                    return d;
                }
            };
        }
    }
}